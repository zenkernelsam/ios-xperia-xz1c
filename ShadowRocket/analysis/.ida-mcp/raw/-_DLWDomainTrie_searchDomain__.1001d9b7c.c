// -[DLWDomainTrie searchDomain:] @ 0x1001d9b7c
id __cdecl -[DLWDomainTrie searchDomain:](DLWDomainTrie *self, SEL a2, id a3)
{
  id v4; // x19
  id *v5; // x0
  unsigned __int64 wildcardCount; // x8
  id *v7; // x21
  id v8; // x20
  id v9; // x0
  NSMutableArray *wildcards; // x22
  _DLWDomainTrieNode *v11; // x2
  id *p_root; // x8
  void **v14; // [xsp+0h] [xbp-90h] BYREF
  __int64 v15; // [xsp+8h] [xbp-88h]
  __int64 (__fastcall *v16)(int, id); // [xsp+10h] [xbp-80h]
  void *v17; // [xsp+18h] [xbp-78h]
  id v18; // [xsp+20h] [xbp-70h]
  __int64 *v19; // [xsp+28h] [xbp-68h]
  __int64 v20; // [xsp+30h] [xbp-60h] BYREF
  __int64 *v21; // [xsp+38h] [xbp-58h]
  __int64 v22; // [xsp+40h] [xbp-50h]
  __int64 (__fastcall *v23)(); // [xsp+48h] [xbp-48h]
  __int64 (__fastcall *v24)(); // [xsp+50h] [xbp-40h]
  id v25; // [xsp+58h] [xbp-38h]

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    if ( CFDictionaryGetCount(self->_domains) >= 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_domains, v4));
      if ( v5 )
        goto LABEL_7;
    }
    wildcardCount = self->_wildcardCount;
    if ( wildcardCount )
    {
      if ( wildcardCount < 0x11
        || (v5 = (id *)objc_retainAutoreleasedReturnValue(-[GCDLRUCache objectForKey:](self->_lru, "objectForKey:", v4))) == 0 )
      {
        v20 = 0;
        v21 = &v20;
        v22 = 0x3032000000LL;
        v23 = sub_1001D9D50;
        v24 = sub_1001D9D60;
        v25 = objc_retain(self->_empty);
        wildcards = self->_wildcards;
        v14 = _NSConcreteStackBlock;
        v15 = 3254779904LL;
        v16 = sub_1001D9D68;
        v17 = &unk_10071DED0;
        v18 = objc_retain(v4);
        v19 = &v20;
        -[NSMutableArray enumerateObjectsUsingBlock:](wildcards, "enumerateObjectsUsingBlock:", &v14);
        v11 = (_DLWDomainTrieNode *)v21[5];
        if ( v11 == self->_empty )
        {
          p_root = &self->_root;
        }
        else
        {
          if ( self->_wildcardCount >= 0x11 )
          {
            -[GCDLRUCache setObject:forKey:](self->_lru, "setObject:forKey:", v14, v15, v16, v17);
            v11 = (_DLWDomainTrieNode *)v21[5];
          }
          p_root = &v11->value;
        }
        v8 = objc_retain(*p_root);
        objc_release(v18);
        _Block_object_dispose(&v20, 8);
        v9 = v25;
        goto LABEL_16;
      }
LABEL_7:
      v7 = v5;
      v8 = objc_retain(v5[2]);
      v9 = v7;
LABEL_16:
      objc_release(v9);
      goto LABEL_17;
    }
    v8 = objc_retain(self->_root);
  }
  else
  {
    v8 = 0;
  }
LABEL_17:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
