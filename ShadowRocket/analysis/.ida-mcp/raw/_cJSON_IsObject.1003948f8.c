// _cJSON_IsObject @ 0x1003948f8
bool __fastcall cJSON_IsObject(_BOOL8 result)
{
  if ( result )
    return *(unsigned __int8 *)(result + 24) == 64;
  return result;
}
