// Shared by every page: loads index.wasm and renders Clay's render commands as absolutely
// positioned HTML elements. A page only declares what's specific to it and calls start():
//
//     import { start } from '../clay.js';
//     start({
//         page: 'art',   // must match a name in PAGE_NAMES (src/pages/pages.c)
//         images: { portrait: '../Frida.png' },
//     });
//
// images: name -> URL. C can use the name as an image's imageData string (CLAY_STRING("portrait"))
//         instead of the URL. They're preloaded. A string that isn't a name is used as a URL as-is.
//
// Adapted from clay/examples/clay-official-website/index.html: keep the struct
// definitions below in sync with clay/clay.h when updating Clay.
const CLAY_RENDER_COMMAND_TYPE_NONE = 0;
const CLAY_RENDER_COMMAND_TYPE_RECTANGLE = 1;
const CLAY_RENDER_COMMAND_TYPE_BORDER = 2;
const CLAY_RENDER_COMMAND_TYPE_TEXT = 3;
const CLAY_RENDER_COMMAND_TYPE_IMAGE = 4;
const CLAY_RENDER_COMMAND_TYPE_SCISSOR_START = 5;
const CLAY_RENDER_COMMAND_TYPE_SCISSOR_END = 6;
const CLAY_RENDER_COMMAND_TYPE_OVERLAY_COLOR_START = 7;
const CLAY_RENDER_COMMAND_TYPE_OVERLAY_COLOR_END = 8;
const CLAY_RENDER_COMMAND_TYPE_CUSTOM = 9;

// 'px': one Clay unit is one CSS pixel.
// 'rem': one Clay unit is one CSS pixel at the default 16px root font size, and the whole page is
// written in rem, so it scales with the visitor's browser font size (layout included).
const UNITS = 'rem';
// CSS pixels per Clay unit: always 1 in px mode, rootFontSize / 16 in rem mode.
let unitScale = 1;

// Formats a length in Clay units for CSS, snapped to whole CSS pixels.
function cssLength(value) {
    if (UNITS === 'rem') {
        return (Math.round(value * unitScale) / unitScale / 16) + 'rem';
    }
    return Math.round(value) + 'px';
}

// Font size in CSS pixels the browser actually renders for a Clay fontSize.
function renderedFontSize(fontSize) {
    return Math.round(fontSize * unitScale);
}

// In rem mode, keeps unitScale in sync with the root font size. A probe element 1rem wide is
// resized by the browser whenever the root font size changes, so there's nothing to poll per frame.
function watchRootFontSize() {
    if (UNITS !== 'rem') return;
    const probe = document.body.appendChild(document.createElement('span'));
    probe.style.cssText = 'position: absolute; visibility: hidden; width: 1rem; height: 0;';
    const update = () => {
        const scale = probe.getBoundingClientRect().width / 16 || 1;
        if (scale === unitScale) return;
        unitScale = scale;
        // Lengths are snapped using the scale, so re-apply everything on the next frame.
        elementCache.forEach(elementData => { elementData.snapshots = []; });
    };
    update();
    new ResizeObserver(update).observe(probe);
}

// Shared by every page. Index = fontId in Clay_TextElementConfig, matching FONT_* in src/ui.c.
const fonts = [
    { family: 'Inter', url: '/fonts/inter/Inter-Regular.ttf' },
    { family: 'InterBold', url: '/fonts/inter/Inter-Bold.ttf' },
].map(({ family, url, weight = 'normal', style = 'normal' }) => ({ family, url, weight: String(weight), style }));

// Set by start() from the page's config.
let images = {};
const FALLBACK_FONT = { family: 'sans-serif', weight: 'normal', style: 'normal' };

function fontFor(fontId) {
    return fonts[fontId] || fonts[0] || FALLBACK_FONT;
}

// CSS font shorthand for a fontId at a size in CSS pixels, as canvas measureText wants it.
function cssFont(fontId, sizePx) {
    const font = fontFor(fontId);
    return `${font.style} ${font.weight} ${sizePx}px "${font.family}"`;
}

// Loads the fonts, resolving once they're ready to measure with.
function loadFonts() {
    return Promise.all(fonts.map(async font => {
        const face = new FontFace(font.family, `url("${new URL(font.url, document.baseURI)}")`, { weight: font.weight, style: font.style });
        document.fonts.add(face);
        try {
            await face.load();
        } catch (error) {
            console.error(`Failed to load font ${font.family} from ${font.url}`, error);
        }
    }));
}

// The CSS the renderer needs. Lives here so pages don't each carry a copy.
function injectStyles() {
    const style = document.createElement('style');
    style.textContent = `
        html {
            overflow: hidden auto; /* tall pages scroll vertically */
        }
        html, body {
            width: 100%;
            height: 100%;
            padding: 0;
            margin: 0;
            pointer-events: none;
        }
        div, a, img {
            position: absolute;
            box-sizing: border-box;
            -webkit-backface-visibility: hidden;
        }
        a {
            cursor: pointer;
            pointer-events: all;
        }
        .text {
            pointer-events: all;
            white-space: pre;
        }
        .text a { /* links inside a line of text flow with it */
            position: static;
            color: inherit;
        }
    `;
    document.head.prepend(style); // first, so the page's own styles win
}

// Tells C which page this is, by writing its name into the buffer C exposes for it.
function setPageName(page) {
    const bytes = new TextEncoder().encode(page);
    const size = instance.exports.PageNameBufferSize();
    if (bytes.length >= size) {
        console.error(`Page name "${page}" is too long (max ${size - 1} bytes)`);
    }
    const length = Math.min(bytes.length, size - 1);
    const buffer = instance.exports.PageNameBuffer();
    memoryU8.set(bytes.subarray(0, length), buffer);
    memoryU8[buffer + length] = 0;
}

let instance;
let memoryDataView;
let memoryU8;
let previousFrameTime;
let frameNumber = 0;
// Clay element id -> { element, lastSeenFrame, snapshots }
const elementCache = new Map();
// Byte offsets into C structs, computed from the definitions below once the module loads.
const offsets = {};
const textDecoder = new TextDecoder("utf-8");
const input = { mouseX: 0, mouseY: 0, mouseDown: false, wheelX: 0, wheelY: 0 };

const colorDefinition = {
    type: 'struct', members: [
        { name: 'r', type: 'float' },
        { name: 'g', type: 'float' },
        { name: 'b', type: 'float' },
        { name: 'a', type: 'float' },
    ]
};
const stringDefinition = {
    type: 'struct', members: [
        { name: 'isStaticallyAllocated', type: 'uint32_t' },
        { name: 'length', type: 'uint32_t' },
        { name: 'chars', type: 'uint32_t' },
    ]
};
const stringSliceDefinition = {
    type: 'struct', members: [
        { name: 'length', type: 'uint32_t' },
        { name: 'chars', type: 'uint32_t' },
        { name: 'baseChars', type: 'uint32_t' },
    ]
};
const borderWidthDefinition = {
    type: 'struct', members: [
        { name: 'left', type: 'uint16_t' },
        { name: 'right', type: 'uint16_t' },
        { name: 'top', type: 'uint16_t' },
        { name: 'bottom', type: 'uint16_t' },
        { name: 'betweenChildren', type: 'uint16_t' },
    ]
};
const cornerRadiusDefinition = {
    type: 'struct', members: [
        { name: 'topLeft', type: 'float' },
        { name: 'topRight', type: 'float' },
        { name: 'bottomLeft', type: 'float' },
        { name: 'bottomRight', type: 'float' },
    ]
};
const textConfigDefinition = {
    type: 'struct', members: [
        { name: 'userData', type: 'uint32_t' },
        { name: 'textColor', ...colorDefinition },
        { name: 'fontId', type: 'uint16_t' },
        { name: 'fontSize', type: 'uint16_t' },
        { name: 'letterSpacing', type: 'uint16_t' },
        { name: 'lineSpacing', type: 'uint16_t' },
        { name: 'wrapMode', type: 'uint8_t' },
        { name: 'disablePointerEvents', type: 'uint8_t' },
        { name: '_padding', type: 'uint16_t' },
    ]
};
const textRenderDataDefinition = {
    type: 'struct', members: [
        { name: 'stringContents', ...stringSliceDefinition },
        { name: 'textColor', ...colorDefinition },
        { name: 'fontId', type: 'uint16_t' },
        { name: 'fontSize', type: 'uint16_t' },
        { name: 'letterSpacing', type: 'uint16_t' },
        { name: 'lineHeight', type: 'uint16_t' },
    ]
};
const rectangleRenderDataDefinition = {
    type: 'struct', members: [
        { name: 'backgroundColor', ...colorDefinition },
        { name: 'cornerRadius', ...cornerRadiusDefinition },
    ]
};
const imageRenderDataDefinition = {
    type: 'struct', members: [
        { name: 'backgroundColor', ...colorDefinition },
        { name: 'cornerRadius', ...cornerRadiusDefinition },
        { name: 'imageData', type: 'uint32_t' },
    ]
};
const customRenderDataDefinition = {
    type: 'struct', members: [
        { name: 'backgroundColor', ...colorDefinition },
        { name: 'cornerRadius', ...cornerRadiusDefinition },
        { name: 'customData', type: 'uint32_t' },
    ]
};
const borderRenderDataDefinition = {
    type: 'struct', members: [
        { name: 'color', ...colorDefinition },
        { name: 'cornerRadius', ...cornerRadiusDefinition },
        { name: 'width', ...borderWidthDefinition },
        { name: 'padding', type: 'uint16_t' },
    ]
};
const clipRenderDataDefinition = {
    type: 'struct', members: [
        { name: 'horizontal', type: 'bool' },
        { name: 'vertical', type: 'bool' },
    ]
};
const customHTMLDataDefinition = {
    type: 'struct', members: [
        { name: 'link', ...stringDefinition },
        { name: 'cursorPointer', type: 'uint8_t' },
        { name: 'disablePointerEvents', type: 'uint8_t' },
        { name: 'disableUnderline', type: 'uint8_t' },
        { name: 'padding', type: 'uint8_t' },
        { name: 'textLinks', type: 'uint32_t' },
        { name: 'textLinkCount', type: 'int32_t' },
    ]
};
const textLinkDefinition = {
    type: 'struct', members: [
        { name: 'start', type: 'int32_t' },
        { name: 'length', type: 'int32_t' },
        { name: 'link', ...stringDefinition },
    ]
};
const renderCommandDefinition = {
    type: 'struct', members: [
        {
            name: 'boundingBox', type: 'struct', members: [
                { name: 'x', type: 'float' },
                { name: 'y', type: 'float' },
                { name: 'width', type: 'float' },
                { name: 'height', type: 'float' },
            ]
        },
        {
            name: 'renderData', type: 'union', members: [
                { name: 'rectangle', ...rectangleRenderDataDefinition },
                { name: 'text', ...textRenderDataDefinition },
                { name: 'image', ...imageRenderDataDefinition },
                { name: 'custom', ...customRenderDataDefinition },
                { name: 'border', ...borderRenderDataDefinition },
                { name: 'clip', ...clipRenderDataDefinition },
            ]
        },
        { name: 'userData', type: 'uint32_t' },
        { name: 'id', type: 'uint32_t' },
        { name: 'zIndex', type: 'int16_t' },
        { name: 'commandType', type: 'uint8_t' },
        { name: '_padding', type: 'uint8_t' },
    ]
};

const primitiveSizes = { float: 4, uint32_t: 4, int32_t: 4, uint16_t: 2, int16_t: 2, uint8_t: 1, bool: 1 };

function getStructTotalSize(definition) {
    if (definition.type === 'struct' || definition.type === 'union') {
        let total = 0;
        for (const member of definition.members) {
            const size = getStructTotalSize(member);
            total = definition.type === 'struct' ? total + size : Math.max(total, size);
        }
        return total;
    }
    if (!(definition.type in primitiveSizes)) throw "Unimplemented C data type " + definition.type;
    return primitiveSizes[definition.type];
}

function readStructAtAddress(address, definition) {
    switch (definition.type) {
        case 'union':
        case 'struct': {
            let struct = { __size: 0 };
            for (const member of definition.members) {
                let result = readStructAtAddress(address, member);
                struct[member.name] = result;
                if (definition.type === 'struct') {
                    struct.__size += result.__size;
                    address += result.__size;
                } else {
                    struct.__size = Math.max(struct.__size, result.__size);
                }
            }
            return struct;
        }
        case 'float': return { value: memoryDataView.getFloat32(address, true), __size: 4 };
        case 'uint32_t': return { value: memoryDataView.getUint32(address, true), __size: 4 };
        case 'int32_t': return { value: memoryDataView.getInt32(address, true), __size: 4 };
        case 'uint16_t': return { value: memoryDataView.getUint16(address, true), __size: 2 };
        case 'int16_t': return { value: memoryDataView.getInt16(address, true), __size: 2 };
        case 'uint8_t': return { value: memoryDataView.getUint8(address, true), __size: 1 };
        case 'bool': return { value: memoryDataView.getUint8(address, true), __size: 1 };
        default: throw "Unimplemented C data type " + definition.type;
    }
}

// Wasm memory can grow, which detaches the old buffer: re-wrap it when that happens.
function refreshMemoryView() {
    if (!memoryDataView || memoryDataView.buffer !== instance.exports.memory.buffer) {
        memoryDataView = new DataView(instance.exports.memory.buffer);
        memoryU8 = new Uint8Array(instance.exports.memory.buffer);
    }
}

function decodeString(chars, length) {
    return textDecoder.decode(new Uint8Array(memoryDataView.buffer, chars, length));
}

function rgba(color) {
    return `rgba(${color.r.value}, ${color.g.value}, ${color.b.value}, ${color.a.value / 255})`;
}

function setCornerRadius(element, cornerRadius) {
    element.style.borderTopLeftRadius = cssLength(cornerRadius.topLeft.value);
    element.style.borderTopRightRadius = cssLength(cornerRadius.topRight.value);
    element.style.borderBottomLeftRadius = cssLength(cornerRadius.bottomLeft.value);
    element.style.borderBottomRightRadius = cssLength(cornerRadius.bottomRight.value);
}

function memberOffset(definition, name) {
    let offset = 0;
    for (const member of definition.members) {
        if (member.name === name) return offset;
        offset += getStructTotalSize(member);
    }
    throw "No member " + name;
}

// Compares wasm memory at [start, start + length) with the copy saved in snapshots[key],
// updating the copy if it differs. Returns true when it changed. Allocates only on change.
function updateSnapshot(snapshots, key, start, length) {
    let snapshot = snapshots[key];
    if (snapshot && snapshot.length === length) {
        let i = 0;
        while (i < length && snapshot[i] === memoryU8[start + i]) i++;
        if (i === length) return false;
    } else {
        snapshot = snapshots[key] = new Uint8Array(length);
    }
    for (let i = 0; i < length; i++) snapshot[i] = memoryU8[start + i];
    return true;
}

// Must match the Key enum in src/input.h.
const NAMED_KEYS = {
    Enter: 256, Escape: 257, Backspace: 258, Tab: 259, Delete: 260,
    ArrowUp: 261, ArrowDown: 262, ArrowLeft: 263, ArrowRight: 264,
    Shift: 265, Control: 266, Alt: 267, Meta: 268,
};

// A KeyboardEvent.key as the key number C uses: its lowercase character, or a NAMED_KEYS value.
// Returns -1 for keys C doesn't track.
function keyNumber(key) {
    if (key in NAMED_KEYS) return NAMED_KEYS[key];
    if (key.length === 1) {
        const code = key.toLowerCase().charCodeAt(0);
        return code < 256 ? code : -1;
    }
    return -1;
}

function setupInput() {
    let wheelResetTimeout = null;
    document.addEventListener("wheel", (event) => {
        input.wheelX = event.deltaX * -0.1;
        input.wheelY = event.deltaY * -0.1;
        clearTimeout(wheelResetTimeout);
        wheelResetTimeout = setTimeout(() => { input.wheelX = 0; input.wheelY = 0; }, 10);
    });
    document.addEventListener("mousemove", (event) => { input.mouseX = event.x; input.mouseY = event.y; });
    document.addEventListener("mousedown", () => { input.mouseDown = true; });
    document.addEventListener("mouseup", () => { input.mouseDown = false; });
    // Keys go straight to C (src/input.c), which tracks what's down/pressed/released.
    // The key a physical key produced is remembered, so releasing it matches even if Shift changed
    // in between (Shift+1 gives "!" on keydown, but "1" on keyup).
    const heldKeys = new Map(); // event.code -> key number
    document.addEventListener("keydown", (event) => {
        const key = keyNumber(event.key);
        if (key < 0) return;
        heldKeys.set(event.code, key);
        instance.exports.KeyDown(key);
    });
    document.addEventListener("keyup", (event) => {
        const key = heldKeys.get(event.code) ?? keyNumber(event.key);
        heldKeys.delete(event.code);
        if (key >= 0) instance.exports.KeyUp(key);
    });
    window.addEventListener("blur", () => {
        heldKeys.clear();
        instance.exports.ReleaseAllKeys();
    });

    function handleTouch(event) {
        if (event.touches.length === 1) {
            input.mouseDown = true;
            input.mouseX = event.changedTouches[0].clientX;
            input.mouseY = event.changedTouches[0].clientY;
        }
    }
    document.addEventListener("touchstart", handleTouch);
    document.addEventListener("touchmove", handleTouch);
    document.addEventListener("touchend", () => { input.mouseDown = false; });
}

export async function start({ page, images: declaredImages = {} }) {
    if (!page) throw new Error("start() needs a page name");
    images = declaredImages;
    for (const url of Object.values(images)) new Image().src = url; // preload
    injectStyles();
    // Fetch the wasm while the fonts load. Relative to this file, so pages can live in any folder.
    const wasm = fetch(new URL('index.wasm', import.meta.url));
    await loadFonts();
    window.htmlRoot = document.body.appendChild(document.createElement('div'));
    const measureContext = document.createElement('canvas').getContext('2d');

    // printf/fprintf output, line by line: stdout to console.log, stderr to console.error.
    const pendingOutput = { 1: '', 2: '' };
    const outputDecoder = new TextDecoder("utf-8");
    const importObject = {
        wasi_snapshot_preview1: {
            fd_write: (fd, iovs, iovsLength, nwrittenAddress) => {
                let written = 0;
                for (let i = 0; i < iovsLength; i++) {
                    const ptr = memoryDataView.getUint32(iovs + i * 8, true);
                    const len = memoryDataView.getUint32(iovs + i * 8 + 4, true);
                    pendingOutput[fd] = (pendingOutput[fd] ?? '') + outputDecoder.decode(memoryU8.subarray(ptr, ptr + len));
                    written += len;
                }
                const lines = pendingOutput[fd].split('\n');
                pendingOutput[fd] = lines.pop();
                for (const line of lines) (fd === 2 ? console.error : console.log)(line);
                memoryDataView.setUint32(nwrittenAddress, written, true);
                return 0;
            },
            fd_close: () => 0,
            fd_seek: () => 70, // ESPIPE: stdout/stderr can't seek
            proc_exit: (code) => { throw new Error(`wasm exited with code ${code}`); },
        },
        env: {
            // Emscripten calls this when malloc grows the wasm memory.
            emscripten_notify_memory_growth: () => refreshMemoryView(),
            randomFloat: () => Math.random(), // RandomFloat() in src/util.h
        },
        clay: {
            measureTextFunction: (addressOfDimensions, textToMeasure, addressOfConfig, userData) => {
                const length = memoryDataView.getUint32(textToMeasure, true);
                const chars = memoryDataView.getUint32(textToMeasure + 4, true);
                const fontId = memoryDataView.getUint16(addressOfConfig + offsets.textConfigFontId, true);
                const fontSize = memoryDataView.getUint16(addressOfConfig + offsets.textConfigFontSize, true);
                // Measure at the size actually rendered, then convert back to Clay units.
                measureContext.font = cssFont(fontId, renderedFontSize(fontSize));
                const metrics = measureContext.measureText(decodeString(chars, length));
                memoryDataView.setFloat32(addressOfDimensions, metrics.width / unitScale, true);
                memoryDataView.setFloat32(addressOfDimensions + 4, (metrics.fontBoundingBoxAscent + metrics.fontBoundingBoxDescent) / unitScale, true);
            },
            queryScrollOffsetFunction: (addressOfOffset, elementId) => {
                const container = document.getElementById(elementId.toString());
                if (container) {
                    memoryDataView.setFloat32(addressOfOffset, -container.scrollLeft, true);
                    memoryDataView.setFloat32(addressOfOffset + 4, -container.scrollTop, true);
                }
            },
        },
    };

    ({ instance } = await WebAssembly.instantiateStreaming(wasm, importObject));
    window.instance = instance;
    refreshMemoryView(); // before any C code runs, so printf during startup can be read
    instance.exports._initialize(); // sets up emscripten's libc; must run before anything else
    setPageName(page); // before Init, so C knows the page from the start
    watchRootFontSize();
    instance.exports.Init(document.documentElement.clientWidth / unitScale, window.innerHeight / unitScale);
    refreshMemoryView();
    offsets.renderCommandSize = getStructTotalSize(renderCommandDefinition);
    offsets.id = memberOffset(renderCommandDefinition, 'id');
    offsets.userData = memberOffset(renderCommandDefinition, 'userData');
    offsets.commandType = memberOffset(renderCommandDefinition, 'commandType');
    const renderData = memberOffset(renderCommandDefinition, 'renderData');
    offsets.textLength = renderData + memberOffset(textRenderDataDefinition, 'stringContents') + memberOffset(stringSliceDefinition, 'length');
    offsets.textChars = renderData + memberOffset(textRenderDataDefinition, 'stringContents') + memberOffset(stringSliceDefinition, 'chars');
    offsets.textBase = renderData + memberOffset(textRenderDataDefinition, 'stringContents') + memberOffset(stringSliceDefinition, 'baseChars');
    offsets.imageData = renderData + memberOffset(imageRenderDataDefinition, 'imageData');
    offsets.stringLength = memberOffset(stringDefinition, 'length');
    offsets.stringChars = memberOffset(stringDefinition, 'chars');
    offsets.textConfigFontId = memberOffset(textConfigDefinition, 'fontId');
    offsets.textConfigFontSize = memberOffset(textConfigDefinition, 'fontSize');
    offsets.customSize = getStructTotalSize(customHTMLDataDefinition);
    offsets.customLinkLength = memberOffset(customHTMLDataDefinition, 'link') + offsets.stringLength;
    offsets.customLinkChars = memberOffset(customHTMLDataDefinition, 'link') + offsets.stringChars;
    offsets.customTextLinks = memberOffset(customHTMLDataDefinition, 'textLinks');
    offsets.customTextLinkCount = memberOffset(customHTMLDataDefinition, 'textLinkCount');
    offsets.textLinkSize = getStructTotalSize(textLinkDefinition);
    offsets.textLinkStart = memberOffset(textLinkDefinition, 'start');
    offsets.textLinkLength = memberOffset(textLinkDefinition, 'length');
    offsets.textLinkUrl = memberOffset(textLinkDefinition, 'link');
    setupInput();
    requestAnimationFrame(renderLoop);
}

// One entry per open scissor (clip) element; reused every frame.
const scissorStack = [];
let scissorDepth = 0;

function pushScissor(element, x, y) {
    const entry = scissorStack[scissorDepth] || (scissorStack[scissorDepth] = {});
    entry.element = element;
    entry.x = x;
    entry.y = y;
    entry.nextElementIndex = 0;
    scissorDepth++;
}

function removeStaleElement(elementData, id) {
    if (elementData.lastSeenFrame !== frameNumber) {
        elementData.element.remove();
        elementCache.delete(id);
    }
}

// Applies a render command to its element. Only called when the command's bytes changed,
// so it's fine for this to allocate.
function applyRenderCommand(elementData, address) {
    const element = elementData.element;
    const renderCommand = readStructAtAddress(address, renderCommandDefinition);
    const box = renderCommand.boundingBox;
    // Snap the edges, not the sizes: rounding x and width separately can push an element 1px into
    // its neighbour, painting over the neighbour's border.
    const snap = value => Math.round(value * unitScale) / unitScale;
    const left = snap(box.x.value);
    const top = snap(box.y.value);
    element.style.transform = `translate(${cssLength(left - snap(elementData.parentX))}, ${cssLength(top - snap(elementData.parentY))})`;
    element.style.width = cssLength(snap(box.x.value + box.width.value) - left);
    element.style.height = cssLength(snap(box.y.value + box.height.value) - top);

    switch (renderCommand.commandType.value) {
        case CLAY_RENDER_COMMAND_TYPE_RECTANGLE: {
            const config = renderCommand.renderData.rectangle;
            element.style.backgroundColor = rgba(config.backgroundColor);
            setCornerRadius(element, config.cornerRadius);
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_BORDER: {
            const config = renderCommand.renderData.border;
            const color = rgba(config.color);
            for (const side of ['left', 'right', 'top', 'bottom']) {
                const width = config.width[side].value;
                const property = 'border' + side[0].toUpperCase() + side.slice(1);
                element.style[property] = width > 0 ? `${cssLength(width)} solid ${color}` : '';
            }
            setCornerRadius(element, config.cornerRadius);
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_IMAGE: {
            setCornerRadius(element, renderCommand.renderData.image.cornerRadius);
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START: {
            element.style.overflow = 'hidden';
            break;
        }
        case CLAY_RENDER_COMMAND_TYPE_TEXT: {
            const config = renderCommand.renderData.text;
            element.className = 'text';
            element.style.color = rgba(config.textColor);
            const font = fontFor(config.fontId.value);
            element.style.fontFamily = `"${font.family}"`;
            element.style.fontWeight = font.weight;
            element.style.fontStyle = font.style;
            element.style.fontSize = UNITS === 'rem'
                ? (renderedFontSize(config.fontSize.value) / unitScale / 16) + 'rem'
                : renderedFontSize(config.fontSize.value) + 'px';
            break;
        }
    }
}

// Only rectangles and text carry CustomHTMLData (see src/app_state.h), as on Clay's website.
function usesCustomData(commandType) {
    return commandType === CLAY_RENDER_COMMAND_TYPE_RECTANGLE || commandType === CLAY_RENDER_COMMAND_TYPE_TEXT;
}

function tagFor(commandType, userData) {
    if (commandType === CLAY_RENDER_COMMAND_TYPE_IMAGE) return 'IMG';
    if (usesCustomData(commandType) && userData !== 0 && memoryDataView.getUint32(userData + offsets.customLinkLength, true) > 0) return 'A';
    return 'DIV';
}

// Swaps the element for one with a different tag (e.g. it gained a link), keeping its place in the DOM.
function retagElement(elementData, id, tag) {
    const element = document.createElement(tag);
    element.id = id;
    elementData.element.replaceWith(element);
    elementData.element = element;
    elementData.snapshots = []; // forces every command for this element to be re-applied
}

// Applies the element's CustomHTMLData: link, cursorPointer and disablePointerEvents.
// Allocates only when the data or the link text changed.
function updateCustomData(elementData, userData) {
    const element = elementData.element;
    const snapshots = elementData.snapshots;
    if (userData === 0) {
        if (snapshots.custom) {
            delete snapshots.custom;
            delete snapshots.link;
            element.removeAttribute('href');
            element.style.cursor = '';
            element.style.pointerEvents = '';
            element.style.textDecoration = '';
        }
        return;
    }
    const linkChars = memoryDataView.getUint32(userData + offsets.customLinkChars, true);
    const linkLength = memoryDataView.getUint32(userData + offsets.customLinkLength, true);
    // The link text lives outside the struct, so it can change while the struct doesn't. Check both.
    const customChanged = updateSnapshot(snapshots, 'custom', userData, offsets.customSize);
    const linkChanged = updateSnapshot(snapshots, 'link', linkChars, linkLength);
    if (!customChanged && !linkChanged) return;

    const custom = readStructAtAddress(userData, customHTMLDataDefinition);
    const link = linkLength > 0 ? textDecoder.decode(memoryU8.subarray(linkChars, linkChars + linkLength)) : '';
    if (link) {
        element.href = link;
    } else {
        element.removeAttribute('href');
    }
    const clickable = link !== '' || custom.cursorPointer.value !== 0;
    element.style.cursor = clickable ? 'pointer' : '';
    element.style.pointerEvents = clickable ? 'all' : custom.disablePointerEvents.value ? 'none' : '';
    element.style.textDecoration = custom.disableUnderline.value ? 'none' : '';
}

function decode(start, length) {
    return textDecoder.decode(memoryU8.subarray(start, start + length));
}

// Writes one line of text, wrapping the parts covered by TextLinks (see src/app_state.h) in <a>.
// A line is a slice of the element's string, so a link can be cut in two by wrapping.
function updateText(elementData, address, userData) {
    const chars = memoryDataView.getUint32(address + offsets.textChars, true);
    const length = memoryDataView.getUint32(address + offsets.textLength, true);
    const lineStart = chars - memoryDataView.getUint32(address + offsets.textBase, true);
    const links = userData ? memoryDataView.getUint32(userData + offsets.customTextLinks, true) : 0;
    const linkCount = userData ? memoryDataView.getInt32(userData + offsets.customTextLinkCount, true) : 0;
    const snapshots = elementData.snapshots;
    const textChanged = updateSnapshot(snapshots, 'text', chars, length);
    const linksChanged = updateSnapshot(snapshots, 'textLinks', links, linkCount * offsets.textLinkSize);
    if (!textChanged && !linksChanged && snapshots.lineStart === lineStart) return;
    snapshots.lineStart = lineStart;

    const parts = [];
    let done = 0; // bytes of the line already written
    for (let i = 0; i < linkCount; i++) {
        const link = links + i * offsets.textLinkSize;
        const linkStart = memoryDataView.getInt32(link + offsets.textLinkStart, true) - lineStart;
        const from = Math.max(linkStart, done);
        const to = Math.min(linkStart + memoryDataView.getInt32(link + offsets.textLinkLength, true), length);
        if (from >= to) continue;
        const url = link + offsets.textLinkUrl;
        const anchor = document.createElement('a');
        anchor.href = decode(memoryDataView.getUint32(url + offsets.stringChars, true), memoryDataView.getUint32(url + offsets.stringLength, true));
        anchor.textContent = decode(chars + from, to - from);
        parts.push(decode(chars + done, from - done), anchor);
        done = to;
    }
    parts.push(decode(chars + done, length - done));
    elementData.element.replaceChildren(...parts);
}

function renderLoopHTML(renderCommandArrayAddress) {
    frameNumber++;
    const length = memoryDataView.getInt32(renderCommandArrayAddress + 4, true);
    let address = memoryDataView.getUint32(renderCommandArrayAddress + 8, true);
    scissorDepth = 0;
    pushScissor(htmlRoot, 0, 0);
    let previousId = 0;

    for (let i = 0; i < length; i++, address += offsets.renderCommandSize) {
        const id = memoryDataView.getUint32(address + offsets.id, true);
        const userData = memoryDataView.getUint32(address + offsets.userData, true);
        const commandType = memoryU8[address + offsets.commandType];
        const parent = scissorStack[scissorDepth - 1];

        if (commandType === CLAY_RENDER_COMMAND_TYPE_SCISSOR_END) {
            scissorDepth--;
            continue;
        }

        const tag = tagFor(commandType, userData);
        let elementData = elementCache.get(id);
        if (!elementData) {
            const element = document.createElement(tag);
            element.id = id;
            elementData = { element, lastSeenFrame: 0, snapshots: [], parentX: 0, parentY: 0 };
            elementCache.set(id, elementData);
        } else if (elementData.element.tagName !== tag && (usesCustomData(commandType) || commandType === CLAY_RENDER_COMMAND_TYPE_IMAGE)) {
            // Other commands sharing this id (border, scissor) don't decide the tag.
            retagElement(elementData, id, tag);
        }
        const element = elementData.element;
        elementData.lastSeenFrame = frameNumber;

        // One element can emit several commands with the same id in a row (e.g. a clip container's
        // SCISSOR_START comes before its background). Only the first one places it in the DOM,
        // and all of them are positioned relative to that parent, not to the element's own clip.
        if (previousId !== id) {
            elementData.parentX = parent.x;
            elementData.parentY = parent.y;
            const children = parent.element.children;
            if (children[parent.nextElementIndex] !== element) {
                parent.element.insertBefore(element, children[parent.nextElementIndex] || null);
            }
            parent.nextElementIndex++;
        }
        previousId = id;

        // Only touch the DOM when this command's bytes changed since last frame.
        if (updateSnapshot(elementData.snapshots, commandType, address, offsets.renderCommandSize)) {
            applyRenderCommand(elementData, address);
        }
        if (usesCustomData(commandType)) {
            updateCustomData(elementData, userData);
        }

        switch (commandType) {
            case CLAY_RENDER_COMMAND_TYPE_TEXT: {
                // The text lives outside the command, so it can change while the command doesn't.
                updateText(elementData, address, userData);
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_IMAGE: {
                // imageData points at a Clay_String holding an image name from the page's config, or a URL.
                const string = memoryDataView.getUint32(address + offsets.imageData, true);
                const chars = memoryDataView.getUint32(string + offsets.stringChars, true);
                const stringLength = memoryDataView.getUint32(string + offsets.stringLength, true);
                if (updateSnapshot(elementData.snapshots, 'src', chars, stringLength)) {
                    const nameOrUrl = textDecoder.decode(memoryU8.subarray(chars, chars + stringLength));
                    element.src = images[nameOrUrl] ?? nameOrUrl;
                }
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_SCISSOR_START: {
                pushScissor(element, memoryDataView.getFloat32(address, true), memoryDataView.getFloat32(address + 4, true));
                break;
            }
            case CLAY_RENDER_COMMAND_TYPE_NONE:
            case CLAY_RENDER_COMMAND_TYPE_RECTANGLE:
            case CLAY_RENDER_COMMAND_TYPE_BORDER:
            case CLAY_RENDER_COMMAND_TYPE_OVERLAY_COLOR_START:
            case CLAY_RENDER_COMMAND_TYPE_OVERLAY_COLOR_END:
            case CLAY_RENDER_COMMAND_TYPE_CUSTOM: break;
            default: console.log("Error: unhandled render command", commandType);
        }
    }

    elementCache.forEach(removeStaleElement);
}

function renderLoop(currentTime) {
    const deltaTime = previousFrameTime === undefined ? 0 : (currentTime - previousFrameTime) / 1000;
    previousFrameTime = currentTime;
    const renderCommandArrayAddress = instance.exports.UpdateDrawFrame(
        document.documentElement.clientWidth / unitScale, window.innerHeight / unitScale,
        input.mouseX / unitScale, (input.mouseY + window.scrollY) / unitScale, input.mouseDown,
        input.wheelX, input.wheelY, deltaTime,
    );
    refreshMemoryView();
    renderLoopHTML(renderCommandArrayAddress);
    requestAnimationFrame(renderLoop);
}
