// -[DLWRewriteRuleParser requestTypeWithString:] @ 0x1001d4548
signed __int64 __cdecl -[DLWRewriteRuleParser requestTypeWithString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  signed __int64 v5; // x20

  v3 = objc_retain(a3);
  v4 = v3;
  if ( v3 )
  {
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("http-request")) & 1) != 0 )
    {
      v5 = 1;
    }
    else if ( ((unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("http-response")) & 1) != 0 )
    {
      v5 = 2;
    }
    else if ( ((unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("http-request-jq")) & 1) != 0 )
    {
      v5 = 3;
    }
    else if ( (unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("http-response-jq")) )
    {
      v5 = 4;
    }
    else
    {
      v5 = 0;
    }
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return v5;
}
