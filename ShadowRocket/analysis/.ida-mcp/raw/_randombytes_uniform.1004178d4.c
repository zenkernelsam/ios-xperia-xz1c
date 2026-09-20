// _randombytes_uniform @ 0x1004178d4
__int64 __fastcall randombytes_uniform(__int64 a1)
{
  __int64 v2; // x0
  __int64 (__fastcall *v3)(__int64); // x1
  __int64 v5; // x0

  v2 = ((__int64 (*)(void))sub_10041783C)();
  v3 = *(__int64 (__fastcall **)(__int64))(*(_QWORD *)&dword_1008044C4[3] + 24LL);
  if ( v3 )
    return v3(a1);
  if ( (unsigned int)a1 < 2 )
    return 0;
  do
  {
    v5 = sub_10041783C(v2);
    v2 = (*(__int64 (__fastcall **)(__int64))(*(_QWORD *)&dword_1008044C4[3] + 8LL))(v5);
  }
  while ( (unsigned int)v2 < -(int)a1 % (unsigned int)a1 );
  return (unsigned int)v2 % (unsigned int)a1;
}
