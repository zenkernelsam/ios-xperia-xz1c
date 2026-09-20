// _ngtcp2_conn_server_negotiate_version @ 0x100477764
__int64 __fastcall ngtcp2_conn_server_negotiate_version(__int64 a1, __int64 a2)
{
  __int64 v2; // x2

  if ( !*(_DWORD *)(a1 + 9992) )
    sub_100528AA0();
  v2 = *(unsigned int *)(a1 + 9976);
  if ( (_DWORD)v2 != *(_DWORD *)a2 )
    sub_100528A78();
  return sub_1004777AC(
           *(_QWORD *)(a1 + 8128),
           *(_QWORD *)(a1 + 8136),
           v2,
           *(_QWORD *)(a2 + 8),
           *(_QWORD *)(a2 + 16),
           v2);
}
