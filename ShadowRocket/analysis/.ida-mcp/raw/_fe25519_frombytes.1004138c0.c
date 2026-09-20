// _fe25519_frombytes @ 0x1004138c0
__int64 *__fastcall fe25519_frombytes(__int64 *result, _QWORD *a2)
{
  __int64 v2; // x9
  __int64 v3; // x10
  __int64 v4; // x11
  __int64 v5; // x12

  v2 = (*(_QWORD *)((char *)a2 + 6) >> 3) & 0x7FFFFFFFFFFFFLL;
  v3 = (*(_QWORD *)((char *)a2 + 12) >> 6) & 0x7FFFFFFFFFFFFLL;
  v4 = (*(_QWORD *)((char *)a2 + 19) >> 1) & 0x7FFFFFFFFFFFFLL;
  v5 = (a2[3] >> 12) & 0x7FFFFFFFFFFFFLL;
  *result = *a2 & 0x7FFFFFFFFFFFFLL;
  result[1] = v2;
  result[2] = v3;
  result[3] = v4;
  result[4] = v5;
  return result;
}
