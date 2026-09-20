// _cJSON_IsNumber @ 0x1003933e0
bool __fastcall cJSON_IsNumber(_BOOL8 result)
{
  if ( result )
    return *(unsigned __int8 *)(result + 24) == 8;
  return result;
}
