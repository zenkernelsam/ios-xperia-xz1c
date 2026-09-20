// _cJSON_IsString @ 0x1003933cc
bool __fastcall cJSON_IsString(_BOOL8 result)
{
  if ( result )
    return *(unsigned __int8 *)(result + 24) == 16;
  return result;
}
