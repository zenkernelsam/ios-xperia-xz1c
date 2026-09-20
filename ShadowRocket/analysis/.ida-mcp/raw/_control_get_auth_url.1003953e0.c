// _control_get_auth_url @ 0x1003953e0
__int64 __fastcall control_get_auth_url(__int64 result)
{
  int v1; // t1

  if ( result )
  {
    v1 = *(unsigned __int8 *)(result + 44);
    result += 44;
    if ( !v1 )
      return 0;
  }
  return result;
}
