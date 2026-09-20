// _cJSON_GetArraySize @ 0x100394204
__int64 __fastcall cJSON_GetArraySize(__int64 result)
{
  _QWORD *v1; // x8

  if ( result )
  {
    v1 = (_QWORD *)(result + 16);
    LODWORD(result) = -1;
    do
    {
      v1 = (_QWORD *)*v1;
      result = (unsigned int)(result + 1);
    }
    while ( v1 );
  }
  return result;
}
