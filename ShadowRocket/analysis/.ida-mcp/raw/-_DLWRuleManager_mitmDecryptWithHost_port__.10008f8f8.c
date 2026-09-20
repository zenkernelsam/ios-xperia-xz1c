// -[DLWRuleManager mitmDecryptWithHost:port:] @ 0x10008f8f8
bool __cdecl -[DLWRuleManager mitmDecryptWithHost:port:](DLWRuleManager *self, SEL a2, id a3, unsigned __int16 a4)
{
  int v4; // w20
  id v6; // x19
  DLWDomainTrie *v7; // x0
  DLWDomainTrie *v8; // x22
  unsigned int v9; // w23
  DLWDomainTrie *v10; // x22
  id v11; // x21
  unsigned int v12; // w0
  bool v14; // w9
  bool v15; // w20

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitmTrie](self, "mitmTrie"));
  if ( v7 && (v8 = v7, v9 = -[DLWRuleManager mitmEnable](self, "mitmEnable"), objc_release(v8), v9) )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitmTrie](self, "mitmTrie"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDomainTrie searchDomain:](v10, "searchDomain:", v6));
    objc_release(v10);
    if ( v11 )
    {
      v12 = (unsigned int)objc_msgSend(v11, "unsignedIntValue");
      v14 = v12 < 0x10000 || v4 == HIWORD(v12);
      v15 = (unsigned __int16)v12 == 1 && v14;
    }
    else
    {
      v15 = 0;
    }
    objc_release(v11);
  }
  else
  {
    v15 = 0;
  }
  objc_release(v6);
  return v15;
}
