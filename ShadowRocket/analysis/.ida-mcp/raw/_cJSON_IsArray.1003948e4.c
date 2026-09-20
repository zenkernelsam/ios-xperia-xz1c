// _cJSON_IsArray @ 0x1003948e4
bool __fastcall cJSON_IsArray(_BOOL8 result)
{
  if ( result )
    return *(unsigned __int8 *)(result + 24) == 32;
  return result;
}
