# Reports how many instructions of each function the tests executed.

function hex(s,    i, n) {
    n = 0
    s = tolower(s)
    sub(/^0x/, "", s)
    for (i = 1; i <= length(s); i++)
        n = n * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1
    return n
}

function report() {
    if (name == "" || total == 0)
        return
    printf "  %s%3d%%%s  %s", (hit == total ? green : red), int(hit * 100 / total), reset, name
    if (hit < total)
        printf "  (not run: %s)", missing
    print ""
    allHit += hit
    allTotal += total
}

kind == "map" && $1 == ".text" && $4 == object { base = hex($2); next }
kind == "coverage" { run[hex($1)] = 1; next }

# "00000634 <Cmd_score>:"
kind == "code" && /^[0-9a-f]+ <.*>:$/ {
    report()
    name = substr($2, 2, length($2) - 3)
    total = hit = missed = 0
    missing = ""
    next
}

# "     634:	push	{r4, lr}". Skips constants and alignment padding.
kind == "code" && /^ *[0-9a-f]+:\t/ && $2 !~ /^\./ {
    offset = $1
    sub(/:$/, "", offset)
    if ($2 == "movs" && $3 == "r0," && $4 == "r0")
        next
    if ($2 == "lsls" && $3 == "r0," && $4 == "r0," && $5 == "#0")
        next
    total++
    if ((base + hex(offset)) in run)
        hit++
    else
    {
        if (++missed <= 8)
            missing = missing (missing == "" ? "" : " ") offset
        else if (missed == 9)
            missing = missing " ..."
    }
}

END {
    report()
    printf "  %d%% of %s\n", (allTotal ? int(allHit * 100 / allTotal) : 0), object
}
