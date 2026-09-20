// -[DLWRuleManager httpMatchWithHost:port:] @ 0x100091cd8
bool __cdecl -[DLWRuleManager httpMatchWithHost:port:](DLWRuleManager *self, SEL a2, id a3, unsigned __int16 a4)
{
  int v4; // w20
  id v6; // x19
  DLWDomainTrie *v7; // x22
  DLWDomainTrie *v8; // x22
  id v9; // x21
  unsigned int v10; // w0
  bool v12; // w9
  bool v13; // w20

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpHostsTrie](self, "httpHostsTrie"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpHostsTrie](self, "httpHostsTrie"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDomainTrie searchDomain:](v8, "searchDomain:", v6));
    objc_release(v8);
    if ( v9 )
    {
      v10 = (unsigned int)objc_msgSend(v9, "unsignedIntValue");
      v12 = v10 < 0x10000 || v4 == HIWORD(v10);
      v13 = (unsigned __int16)v10 == 1 && v12;
    }
    else
    {
      v13 = 0;
    }
    objc_release(v9);
  }
  else
  {
    v13 = 0;
  }
  objc_release(v6);
  return v13;
}
