// _VLESS_ENC_get_rbio @ 0x1004c9708
__int64 __fastcall VLESS_ENC_get_rbio(__int64 result)
{
  if ( result )
    return *(_QWORD *)(result + 16);
  return result;
}
