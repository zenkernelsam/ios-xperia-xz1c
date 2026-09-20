// _tcp_rexmit_rto_commit @ 0x1004469e8
__int64 __fastcall tcp_rexmit_rto_commit(int *a1)
{
  int v1; // w8

  v1 = *((unsigned __int8 *)a1 + 122);
  if ( v1 != 255 )
    *((_BYTE *)a1 + 122) = v1 + 1;
  return tcp_output(a1);
}
