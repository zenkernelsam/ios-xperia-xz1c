// _randombytes_buf @ 0x10041795c
__int64 __fastcall randombytes_buf(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = sub_10041783C(a1);
  if ( a2 )
    return (*(__int64 (__fastcall **)(__int64, __int64))(*(_QWORD *)&dword_1008044C4[3] + 32LL))(a1, a2);
  return result;
}
