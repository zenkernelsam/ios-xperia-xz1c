// -[DLWScriptStream HTTPASCIILength:length:] @ 0x10011aea8
int __cdecl -[DLWScriptStream HTTPASCIILength:length:](
        DLWScriptStream *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  char *v6; // x0
  char *v7; // x8
  unsigned __int64 v8; // x0
  char *v9; // x9
  int v10; // w10
  char *v11; // x8
  int v12; // t1

  v6 = strstr((char *)a3, "\r\n\r\n");
  if ( v6 )
  {
    v7 = v6;
    v8 = v6 - (_BYTE *)a3 + 4;
    if ( v8 < a4 )
    {
      v9 = (char *)a3 + v8;
      v10 = (_DWORD)v7 - (_DWORD)a3 + 3;
      v11 = (char *)((_BYTE *)a3 + a4 - v7 - 4);
      LODWORD(v8) = v10;
      while ( 1 )
      {
        v12 = *v9++;
        if ( v12 < 0 )
          break;
        LODWORD(v8) = v8 + 1;
        if ( !--v11 )
        {
          LODWORD(v8) = a4;
          return v8;
        }
      }
    }
  }
  else
  {
    LODWORD(v8) = a4;
  }
  return v8;
}
