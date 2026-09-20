// -[DLWSudokuBackend usesMuxAdapter] @ 0x100111bf8 size=0x70
bool __cdecl -[DLWSudokuBackend usesMuxAdapter](DLWSudokuBackend *self, SEL a2)
{
  DLWServer *v4; // x19
  bool v5; // w20

  if ( -[DLWSudokuBackend mode](self, "mode") || -[DLWBackend isDatagram](self, "isDatagram") )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v5 = +[DLWSudokuConfig usesNativeMuxForServer:](&OBJC_CLASS___DLWSudokuConfig, "usesNativeMuxForServer:", v4);
  objc_release(v4);
  return v5;
}