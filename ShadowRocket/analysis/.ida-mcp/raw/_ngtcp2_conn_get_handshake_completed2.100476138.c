// _ngtcp2_conn_get_handshake_completed2 @ 0x100476138
__int64 __fastcall ngtcp2_conn_get_handshake_completed2(__int64 a1)
{
  unsigned int v1; // w8
  unsigned int v2; // w8

  v1 = *(_DWORD *)(a1 + 9984);
  if ( (v1 & 1) == 0 || !*(_QWORD *)(a1 + 976) )
    return 0;
  v2 = (v1 >> 8) & 1;
  if ( *(_QWORD *)(a1 + 952) )
    return v2;
  else
    return 0;
}
