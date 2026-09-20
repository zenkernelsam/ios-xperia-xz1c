// _randombytes_stir @ 0x1004178a8
__int64 (*randombytes_stir())(void)
{
  __int64 (*result)(void); // x0

  sub_10041783C();
  result = *(__int64 (**)(void))(*(_QWORD *)&dword_1008044C4[3] + 16LL);
  if ( result )
    return (__int64 (*)(void))result();
  return result;
}
