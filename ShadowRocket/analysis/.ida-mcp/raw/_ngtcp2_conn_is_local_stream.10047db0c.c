// _ngtcp2_conn_is_local_stream @ 0x10047db0c
bool __fastcall ngtcp2_conn_is_local_stream(__int64 a1, char a2)
{
  return (a2 & 1) == *(_DWORD *)(a1 + 9992);
}
