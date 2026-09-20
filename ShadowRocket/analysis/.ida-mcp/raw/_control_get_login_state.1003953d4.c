// _control_get_login_state @ 0x1003953d4
__int64 __fastcall control_get_login_state(__int64 result)
{
  if ( result )
    return *(unsigned int *)(result + 40);
  return result;
}
