// _tcp_pcb_remove @ 0x100442f50
__int64 __fastcall tcp_pcb_remove(__int64 *a1, __int64 a2)
{
  __int64 v3; // x8
  __int64 v4; // x9
  __int64 result; // x0
  int v6; // w8
  __int16 v8; // w8

  v3 = *a1;
  if ( *a1 == a2 )
  {
LABEL_5:
    *a1 = *(_QWORD *)(v3 + 56);
  }
  else
  {
    while ( v3 )
    {
      v4 = v3;
      v3 = *(_QWORD *)(v3 + 56);
      if ( v3 == a2 )
      {
        a1 = (__int64 *)(v4 + 56);
        v3 = a2;
        goto LABEL_5;
      }
    }
  }
  *(_QWORD *)(a2 + 56) = 0;
  result = tcp_pcb_purge(a2);
  v6 = *(_DWORD *)(a2 + 72);
  if ( v6 != 1 && v6 != 10 )
  {
    v8 = *(_WORD *)(a2 + 82);
    if ( (v8 & 1) != 0 )
    {
      *(_WORD *)(a2 + 82) = v8 | 2;
      result = tcp_output(a2);
    }
  }
  *(_DWORD *)(a2 + 72) = 0;
  *(_WORD *)(a2 + 78) = 0;
  return result;
}
