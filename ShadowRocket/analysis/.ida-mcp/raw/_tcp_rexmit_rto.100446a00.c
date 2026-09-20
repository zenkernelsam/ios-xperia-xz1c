// _tcp_rexmit_rto @ 0x100446a00
__int64 __fastcall tcp_rexmit_rto(__int64 a1)
{
  __int64 result; // x0
  int v3; // w8

  result = tcp_rexmit_rto_prepare(a1);
  if ( !(_DWORD)result )
  {
    v3 = *(unsigned __int8 *)(a1 + 122);
    if ( v3 != 255 )
      *(_BYTE *)(a1 + 122) = v3 + 1;
    return tcp_output((int *)a1);
  }
  return result;
}
