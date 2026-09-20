// _pbuf_alloc @ 0x100441e3c
char *__fastcall pbuf_alloc(unsigned __int16 a1, int a2, int a3)
{
  char v3; // w21
  unsigned __int16 v4; // w19
  char *result; // x0
  _QWORD *v7; // x23
  char *v8; // x21
  _QWORD *v9; // x8
  unsigned int v10; // w9

  v3 = a3;
  v4 = a2;
  result = 0;
  if ( a3 > 385 )
  {
    if ( a3 == 386 )
    {
      v7 = 0;
      v8 = 0;
      while ( 1 )
      {
        result = (char *)memp_malloc(7u);
        if ( !result )
          break;
        v9 = result;
        v10 = (4096 - ((a1 + 7) & 0xFFF8)) & 0xFFF8;
        *(_QWORD *)result = 0;
        *((_QWORD *)result + 1) = (unsigned __int64)&result[a1 + 31] & 0xFFFFFFFFFFFFFFF8LL;
        *((_WORD *)result + 8) = v4;
        if ( v4 < v10 )
          LOWORD(v10) = v4;
        *((_WORD *)result + 9) = v10;
        *((_DWORD *)result + 5) = 65666;
        if ( v8 )
        {
          *v7 = result;
          result = v8;
        }
        a1 = 0;
        v4 -= v10;
        v7 = v9;
        v8 = result;
        if ( !v4 )
          return result;
      }
      pbuf_free_ooseq_pending = 1;
      if ( v8 )
        pbuf_free(v8);
      return 0;
    }
    else if ( a3 == 640 )
    {
      result = (char *)mem_malloc(((a1 + 7) & 0x1FFF8) + ((a2 + 7) & 0x1FFF8u) + 24);
      if ( result )
      {
        *(_QWORD *)result = 0;
        *((_QWORD *)result + 1) = (unsigned __int64)&result[a1 + 31] & 0xFFFFFFFFFFFFFFF8LL;
        *((_WORD *)result + 8) = v4;
        *((_WORD *)result + 9) = v4;
        *((_DWORD *)result + 5) = 65664;
      }
    }
  }
  else if ( a3 == 1 || a3 == 65 )
  {
    result = (char *)memp_malloc(6u);
    if ( result )
    {
      *(_QWORD *)result = 0;
      *((_QWORD *)result + 1) = 0;
      *((_WORD *)result + 8) = v4;
      *((_WORD *)result + 9) = v4;
      result[20] = v3;
      *(_WORD *)(result + 21) = 256;
      result[23] = 0;
    }
  }
  return result;
}
