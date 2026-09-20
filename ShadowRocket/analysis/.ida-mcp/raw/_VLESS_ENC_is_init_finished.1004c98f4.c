// _VLESS_ENC_is_init_finished @ 0x1004c98f4
bool __fastcall VLESS_ENC_is_init_finished(_BOOL8 result)
{
  if ( result )
    return *(_DWORD *)(result + 32) == 2;
  return result;
}
