// _pbuf_free @ 0x100441fc4
__int64 __fastcall pbuf_free(__int64 a1)
{
  __int64 v1; // x19
  unsigned __int8 v2; // w20
  char v3; // w8
  __int64 v4; // x1
  int v5; // w8
  __int64 v6; // x0

  if ( a1 )
  {
    v1 = a1;
    v2 = 0;
    while ( 1 )
    {
      v3 = *(_BYTE *)(v1 + 22) - 1;
      *(_BYTE *)(v1 + 22) = v3;
      if ( v3 )
        return v2;
      v4 = v1;
      v1 = *(_QWORD *)v1;
      if ( (*(_BYTE *)(v4 + 21) & 2) != 0 )
      {
        (*(void (__fastcall **)(__int64))(v4 + 24))(v4);
      }
      else
      {
        v5 = *(_BYTE *)(v4 + 20) & 0xF;
        if ( (*(_BYTE *)(v4 + 20) & 0xF) == 0 )
        {
          mem_free(v4);
          goto LABEL_13;
        }
        if ( v5 == 1 )
        {
          v6 = 6;
          goto LABEL_11;
        }
        if ( v5 == 2 )
        {
          v6 = 7;
LABEL_11:
          memp_free(v6, (_QWORD *)v4);
        }
      }
LABEL_13:
      ++v2;
      if ( !v1 )
        return v2;
    }
  }
  return 0;
}
