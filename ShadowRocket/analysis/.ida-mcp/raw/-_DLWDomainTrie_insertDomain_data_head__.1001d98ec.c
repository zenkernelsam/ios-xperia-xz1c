// -[DLWDomainTrie insertDomain:data:head:] @ 0x1001d98ec
bool __cdecl -[DLWDomainTrie insertDomain:data:head:](DLWDomainTrie *self, SEL a2, id a3, id a4, bool a5)
{
  _BOOL4 v5; // w24
  NSString *v8; // x20
  id v9; // x19
  NSUInteger v10; // x21
  NSString *v11; // x26
  NSString *v12; // x25
  NSString *v13; // x25
  __int64 v14; // x1
  __CFDictionary *tmpWildcards; // x0
  id *v16; // x0
  id *v17; // x25
  NSMutableArray *wildcards; // x0
  __CFDictionary *domains; // x0

  v5 = a5;
  v8 = (NSString *)objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = -[NSString length](v8, "length");
  if ( v10 )
  {
    if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("*"))
      || -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR(".*")) )
    {
      objc_storeStrong(&self->_root, a4);
      goto LABEL_21;
    }
    if ( -[NSString hasPrefix:](v8, "hasPrefix:", CFSTR("+")) )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v8, "substringToIndex:", 1));
      v12 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("*%@"), v11));
      objc_release(v8);
      v8 = v11;
    }
    else
    {
      if ( !-[NSString hasPrefix:](v8, "hasPrefix:", CFSTR(".")) )
        goto LABEL_10;
      v12 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("*%@"), v8));
    }
    objc_release(v8);
    v8 = v12;
LABEL_10:
    v13 = v8;
    v8 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v8, "lowercaseString"));
    objc_release(v13);
    if ( strpbrk((char *)-[NSString UTF8String](objc_retainAutorelease(v8), "UTF8String"), "*?") )
    {
      tmpWildcards = self->_tmpWildcards;
      if ( tmpWildcards )
      {
        v16 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(tmpWildcards, v8));
        if ( v16 )
        {
          v17 = v16;
          objc_storeStrong(v16 + 2, a4);
LABEL_20:
          objc_release(v17);
          goto LABEL_21;
        }
      }
      ++self->_wildcardCount;
      v17 = (id *)objc_opt_new(&OBJC_CLASS____DLWDomainTrieNode, v14);
      objc_storeStrong(v17 + 2, a4);
      objc_storeStrong(v17 + 1, v8);
      wildcards = self->_wildcards;
      if ( v5 )
        -[NSMutableArray insertObject:atIndex:](wildcards, "insertObject:atIndex:", v17, 0);
      else
        -[NSMutableArray addObject:](wildcards, "addObject:", v17);
      domains = self->_tmpWildcards;
      if ( !domains )
        goto LABEL_20;
    }
    else
    {
      v17 = (id *)objc_opt_new(&OBJC_CLASS____DLWDomainTrieNode, v14);
      objc_storeStrong(v17 + 2, a4);
      domains = self->_domains;
    }
    CFDictionarySetValue(domains, v8, v17);
    goto LABEL_20;
  }
LABEL_21:
  objc_release(v9);
  objc_release(v8);
  return v10 != 0;
}
