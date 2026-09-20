// _cron_parse_expr @ 0x1003aca38
__int64 __fastcall cron_parse_expr(__int64 a1, __int64 a2, const char **a3)
{
  const char **v3; // x21
  void *v4; // x19
  const char *v5; // x8
  char v7; // [xsp+8h] [xbp-38h] BYREF

  if ( a3 )
    v3 = a3;
  else
    v3 = (const char **)&v7;
  *v3 = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      v4 = (void *)sub_1003ACBD0();
      v5 = "Invalid number of fields, expression must consist of 5 or 6 fields";
    }
    else
    {
      v4 = 0;
      v5 = "Invalid NULL target";
    }
  }
  else
  {
    v4 = 0;
    v5 = "Invalid NULL expression";
  }
  *v3 = v5;
  return sub_1003AD264(v4);
}
