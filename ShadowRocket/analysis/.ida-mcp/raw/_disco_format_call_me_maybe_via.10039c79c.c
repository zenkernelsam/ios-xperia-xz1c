// _disco_format_call_me_maybe_via @ 0x10039c79c
__int64 __fastcall disco_format_call_me_maybe_via(_WORD *a1, unsigned __int64 a2, __int64 a3)
{
  __int64 result; // x0
  bool v5; // cf
  unsigned __int64 v6; // x1

  result = 0;
  v5 = a2 >= 2;
  v6 = a2 - 2;
  if ( v5 && a1 && a3 )
  {
    result = sub_10039C7E4(a1 + 1, v6);
    if ( result )
    {
      *a1 = 7;
      result += 2;
    }
  }
  return result;
}
