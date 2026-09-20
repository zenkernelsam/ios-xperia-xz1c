// _VLESS_ENC_has_pending @ 0x1004c9908
bool __fastcall VLESS_ENC_has_pending(_BOOL8 result)
{
  if ( result )
    return *(_QWORD *)(result + 944) != 0;
  return result;
}
