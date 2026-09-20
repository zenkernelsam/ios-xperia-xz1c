// _onigenc_unicode_apply_all_case_fold @ 0x1003ef690
__int64 __fastcall onigenc_unicode_apply_all_case_fold(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0

  result = sub_1003EF73C(a1, 0, 4296, a2, a3);
  if ( !(_DWORD)result )
  {
    result = sub_1003EF73C(a1, 4296, 4299, a2, a3);
    if ( !(_DWORD)result )
    {
      result = 0;
      if ( (a1 & 0x40000000) != 0 )
      {
        result = sub_1003EF8A8(0, 261, a2, a3);
        if ( !(_DWORD)result )
        {
          result = sub_1003EF8A8(261, 265, a2, a3);
          if ( !(_DWORD)result )
            return sub_1003EF9FC(a2, a3);
        }
      }
    }
  }
  return result;
}
