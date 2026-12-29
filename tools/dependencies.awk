/^Note: including file:/ {
    sub(/^Note: including file: */, "")
    gsub(/\\/, "/")
    sub(/\r$/, "")
    sub(/^[Zz]:/, "")
    # Wine can lowercase the absolute Windows spelling of the project root.
    if (index(tolower($0), tolower(root)) == 1)
        name = substr($0, length(root) + 1)
    else if ($0 !~ /^([A-Za-z]:|\/)/)
        name = $0
    else
        next
    print target ": " name
    print name ":"
}
