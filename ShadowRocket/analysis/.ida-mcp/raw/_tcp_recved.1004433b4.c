// _tcp_recved @ 0x1004433b4
__int64 __fastcall tcp_recved(__int64 result, int a2)
{
  __int64 v2; // x19
  unsigned int v3; // w8

  if ( result )
  {
    v2 = result;
    v3 = *(unsigned __int16 *)(result + 96) + a2;
    if ( v3 >= 0xFFFF )
      LOWORD(v3) = -1;
    *(_WORD *)(result + 96) = v3;
    result = tcp_update_rcv_ann_wnd(result);
    if ( (unsigned int)result >> 4 >= 0x3E9 )
    {
      *(_WORD *)(v2 + 82) |= 2u;
      return tcp_output(v2);
    }
  }
  return result;
}
