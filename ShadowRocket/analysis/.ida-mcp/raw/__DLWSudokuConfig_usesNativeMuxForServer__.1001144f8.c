// +[DLWSudokuConfig usesNativeMuxForServer:] @ 0x1001144f8
bool __cdecl +[DLWSudokuConfig usesNativeMuxForServer:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  unsigned int v5; // w21

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "type"));
  if ( !(unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("Sudoku"))
    || !(unsigned int)objc_msgSend(v3, "mux")
    || (unsigned int)objc_msgSend(v3, "xtls")
    || ((unsigned int)objc_msgSend(v3, "isSingleMux") & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "isSingleQuic") & 1) != 0
    || ((unsigned int)objc_msgSend(v3, "supportsPluginMux") & 1) != 0 )
  {
    LOBYTE(v5) = 0;
  }
  else
  {
    v5 = (unsigned int)objc_msgSend(v3, "supportsHTTP2") ^ 1;
  }
  objc_release(v4);
  objc_release(v3);
  return v5;
}
