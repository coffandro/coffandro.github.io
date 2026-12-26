# Copies the page INPUT to OUTPUT, replacing its "<!-- head -->" marker with the contents of HEAD.
#     cmake -DHEAD=... -DINPUT=... -DOUTPUT=... -P inject_head.cmake
set(MARKER "<!-- head -->")

file(READ "${HEAD}" head)
string(STRIP "${head}" head)
file(READ "${INPUT}" page)

string(FIND "${page}" "${MARKER}" marker_position)
if(marker_position EQUAL -1)
    message(FATAL_ERROR "${INPUT} has no ${MARKER} marker")
endif()

string(REPLACE "${MARKER}" "${head}" page "${page}")
file(WRITE "${OUTPUT}" "${page}")
