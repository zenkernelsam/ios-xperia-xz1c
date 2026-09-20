// _onigenc_ascii_mbc_case_fold @ 0x1003dd4b0
__int64 __fastcall onigenc_ascii_mbc_case_fold(__int64 a1, _QWORD *a2, __int64 a3, _BYTE *a4)
{
  *a4 = OnigEncAsciiToLowerCaseTable[*(unsigned __int8 *)(*a2)++];
  return 1;
}
