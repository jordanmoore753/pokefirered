# Writes an assembly file that connects the tests to the compiled game.
#
# For every symbol the tests use, it looks up the address in the game. Functions
# get a tiny jump to the real one, variables get the real address. Because this
# reads the symbol tables directly, tests can use static symbols too.
#
# Inputs, in order, each preceded by a kind=... argument:
#   kind=needed   nm -u of the test objects
#   kind=map      the game's linker map
#   kind=object   objdump -t of a source file under test (with object=path)
#   kind=game     nm of the game's ELF

function hex(s,    i, n) {
    n = 0
    s = tolower(s)
    sub(/^0x/, "", s)
    for (i = 1; i <= length(s); i++)
        n = n * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1
    return n
}

function add(name, address, isFunction) {
    addr[name] = address
    func_[name] = isFunction
}

kind == "needed" && $1 == "U" { needed[$2] = 1; next }

# " .text   0x080c6d0c   0x2a9c src/battle_ai_script_commands.o"
kind == "map" && NF == 4 && $2 ~ /^0x/ && $3 ~ /^0x/ { base[$4, $1] = hex($2); next }

# "00000634 l     F .text  00000044 Cmd_score". These win over the game-wide
# list, as a few static names are also used in other source files.
kind == "object" && $1 ~ /^[0-9a-f]+$/ && NF >= 5 && (object, $(NF - 2)) in base {
    exact[$NF] = 1
    add($NF, base[object, $(NF - 2)] + hex($1), $(NF - 2) == ".text")
    next
}

kind == "game" && NF == 3 && !($3 in exact) {
    if ($3 in addr && !($3 in global) && $2 !~ /[A-Z]/)
        ambiguous[$3] = 1
    if (!($3 in global))
        add($3, hex($1), $2 ~ /[tT]/)
    if ($2 ~ /[A-Z]/) {
        global[$3] = 1
        delete ambiguous[$3]
    }
    next
}

END {
    print "\t.syntax unified\n\t.text\n\t.thumb"
    for (name in needed) {
        target = name
        isAddress = sub(/^AddressOf_/, "", target)
        if (!(target in addr))
            continue # The linker names it, and only the tests that use it fail.
        if (target in ambiguous) {
            print "error: more than one static symbol is called " target > "/dev/stderr"
            continue
        }
        print "\t.global " name
        if (isAddress)
            printf "\t.set %s, 0x%08x\n", name, addr[target] + 1 - addr[target] % 2
        else if (func_[target])
            printf "\t.align 2\n\t.thumb_func\n%s:\n\tpush {r3}\n\tldr r3, 1f\n\tmov ip, r3\n\tpop {r3}\n\tbx ip\n\t.align 2\n1:\t.4byte 0x%08x\n", name, addr[target] + 1 - addr[target] % 2
        else
            printf "\t.set %s, 0x%08x\n", name, addr[target]
    }
}
