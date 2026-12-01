# Convert the Markdown subset used by the Windows README files to plain text.
# Supports headings, paragraphs, lists and fenced code (including list nesting).
# Inline code delimiters are removed outside fences; code content is preserved.
# Windows distribution text uses UTF-8 and CRLF; no extra conversion tool needed.
function emit(s) { printf "%s\r\n", s }
{
    sub(/\r$/, "")
    if (in_code) {
        if ($0 ~ /^[ \t]*```[ \t]*$/) {
            in_code = 0
            next
        }
        emit(indent "    " substr($0, length(indent) + 1))
        next
    }
    if ($0 ~ /^[ \t]*```[[:alnum:]_-]*[ \t]*$/) {
        match($0, /^[ \t]*/)
        indent = substr($0, 1, RLENGTH)
        in_code = 1
        next
    }
    if ($0 ~ /^#+ /) {
        match($0, /^#+ /)
        level = RLENGTH - 1
        heading = substr($0, RLENGTH + 1)
        gsub(/`/, "", heading)
        emit(heading)
        if (level == 1) emit("============================================================")
        else if (level == 2) emit("------------------------------------------------------------")
        next
    }
    gsub(/`/, "")
    emit($0)
}
END {
    if (in_code) exit 1
}
