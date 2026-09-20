// _tcp_pcb_purge @ 0x10044377c
__int64 *__fastcall tcp_pcb_purge(__int64 *result)
{
  __int64 *v1; // x19
  unsigned int v2; // w8
  bool v3; // cc
  int v4; // w8
  __int64 v6; // x0
  _QWORD *v7; // x0
  _QWORD *v8; // x20
  _QWORD *v9; // x0
  _QWORD *v10; // x20
  __int64 *v11; // x20

  if ( result )
  {
    v1 = result;
    v2 = *((_DWORD *)result + 18);
    v3 = v2 > 0xA;
    v4 = (1 << v2) & 0x403;
    if ( v3 || v4 == 0 )
    {
      v6 = result[24];
      if ( v6 )
      {
        pbuf_free(v6);
        v1[24] = 0;
      }
      v7 = (_QWORD *)v1[23];
      if ( v7 )
      {
        do
        {
          v8 = (_QWORD *)*v7;
          tcp_seg_free();
          v7 = v8;
        }
        while ( v8 );
        v1[23] = 0;
      }
      *((_WORD *)v1 + 52) = -1;
      v9 = (_QWORD *)v1[21];
      if ( v9 )
      {
        do
        {
          v10 = (_QWORD *)*v9;
          tcp_seg_free();
          v9 = v10;
        }
        while ( v10 );
      }
      result = (__int64 *)v1[22];
      if ( result )
      {
        do
        {
          v11 = (__int64 *)*result;
          tcp_seg_free();
          result = v11;
        }
        while ( v11 );
      }
      v1[21] = 0;
      v1[22] = 0;
    }
  }
  return result;
}
