// -[DLWRuleManager alwaysRealAddressWithDomain:] @ 0x100091b08
bool __cdecl -[DLWRuleManager alwaysRealAddressWithDomain:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  bool v5; // w20
  DLWDomainTrie *v6; // x21
  DLWDomainTrie *v7; // x21
  id v8; // x0

  v4 = objc_retain(a3);
  if ( -[DLWRuleManager alwaysIPAddress](self, "alwaysIPAddress") )
  {
    v5 = 1;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager alwaysRealIPTrie](self, "alwaysRealIPTrie"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager alwaysRealIPTrie](self, "alwaysRealIPTrie"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDomainTrie searchDomain:](v7, "searchDomain:", v4));
      v5 = v8 != 0;
      objc_release(v8);
      objc_release(v7);
    }
    else
    {
      v5 = 0;
    }
  }
  objc_release(v4);
  return v5;
}
