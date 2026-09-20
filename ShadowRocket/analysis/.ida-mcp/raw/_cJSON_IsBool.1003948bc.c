// _cJSON_IsBool @ 0x1003948bc
bool __fastcall cJSON_IsBool(_BOOL8 result)
{
  if ( result )
    return (*(_BYTE *)(result + 24) & 3) != 0;
  return result;
}
