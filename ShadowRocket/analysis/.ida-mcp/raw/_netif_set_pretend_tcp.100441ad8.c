// _netif_set_pretend_tcp @ 0x100441ad8
__int64 __fastcall netif_set_pretend_tcp(__int64 result, int a2)
{
  *(_BYTE *)(result + 211) = *(_BYTE *)(result + 211) & 0x7F | ((a2 != 0) << 7);
  return result;
}
