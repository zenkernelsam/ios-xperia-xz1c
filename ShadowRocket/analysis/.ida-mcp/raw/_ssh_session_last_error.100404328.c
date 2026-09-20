// _ssh_session_last_error @ 0x100404328 size=0x38
const char *__fastcall ssh_session_last_error(__int64 a1)
{
  __int64 v1; // x8

  if ( !a1 )
    return "NULL session";
  v1 = *(unsigned int *)(a1 + 192);
  if ( (unsigned int)v1 > 0x32 )
    return "Unknown error";
  else
    return (const char *)*((_QWORD *)&off_1007314F0 + v1);
}