// _ngtcp2_log_tx_fr @ 0x10048baa4
__int64 __fastcall ngtcp2_log_tx_fr(__int64 result)
{
  if ( (*(_QWORD *)result || *(_QWORD *)(result + 8)) && (*(_BYTE *)(result + 16) & 4) != 0 )
    return sub_10048A278();
  return result;
}
