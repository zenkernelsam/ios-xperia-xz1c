// -[DLWRewriteRuleParser behaviorWithString:] @ 0x1001d4644
signed __int64 __cdecl -[DLWRewriteRuleParser behaviorWithString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v3; // x19
  signed __int64 v4; // x20

  v3 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("header-add")) & 1) != 0 )
  {
    v4 = 1;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("header-del")) & 1) != 0 )
  {
    v4 = 2;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("header-replace")) & 1) != 0 )
  {
    v4 = 3;
  }
  else if ( (unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("header-replace-regex")) )
  {
    v4 = 4;
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
