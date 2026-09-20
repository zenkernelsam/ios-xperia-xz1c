// -[DLWSudokuBackend effectiveMode] @ 0x100111c68 size=0x4c
unsigned __int64 __cdecl -[DLWSudokuBackend effectiveMode](DLWSudokuBackend *self, SEL a2)
{
  if ( (void *)-[DLWSudokuBackend mode](self, "mode") == (void *)1 )
    return -[DLWSudokuBackend mode](self, "mode");
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    return 2;
  return 0;
}