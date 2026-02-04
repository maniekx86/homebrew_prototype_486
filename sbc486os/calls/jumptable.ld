OUTPUT_FORMAT("binary")

SECTIONS
{
    . = 0xFF800;
    .jumptable : {
        *(.jumptable)
    }
}