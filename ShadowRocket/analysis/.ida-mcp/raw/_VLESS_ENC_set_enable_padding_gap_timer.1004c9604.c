// _VLESS_ENC_set_enable_padding_gap_timer @ 0x1004c9604
_DWORD *__fastcall VLESS_ENC_set_enable_padding_gap_timer(_DWORD *result, int a2)
{
  if ( result && !result[8] && !result[10] )
    result[12] = a2 != 0;
  return result;
}
