// _cJSON_IsTrue @ 0x1003948a8
bool __fastcall cJSON_IsTrue(_BOOL8 result)
{
  if ( result )
    return *(unsigned __int8 *)(result + 24) == 2;
  return result;
}
