// _cJSON_IsNull @ 0x1003948d0
bool __fastcall cJSON_IsNull(_BOOL8 result)
{
  if ( result )
    return *(unsigned __int8 *)(result + 24) == 4;
  return result;
}
