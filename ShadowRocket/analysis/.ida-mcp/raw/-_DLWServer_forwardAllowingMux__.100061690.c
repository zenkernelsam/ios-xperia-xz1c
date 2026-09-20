// -[DLWServer forwardAllowingMux:] @ 0x100061690
id __cdecl -[DLWServer forwardAllowingMux:](DLWServer *self, SEL a2, bool a3)
{
  NSString *v3; // x20
  unsigned int v6; // w21
  NSString *v7; // x22
  NSString *v8; // x24
  NSString *v9; // x25
  unsigned __int8 v10; // w23
  int v11; // w8
  DLWPolicyGroup *group; // x0
  NSString *v13; // x19
  id v14; // x21
  id v15; // x20
  NSString *v16; // x0
  DLWRuleManager *v18; // x20
  NSString *chain; // x2
  id v20; // x21
  id v21; // x23
  NSString *v22; // x22
  id v23; // [xsp+8h] [xbp-48h] BYREF

  v6 = -[DLWServer xtls](self, "xtls");
  if ( v6 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("Trojan")) )
      goto LABEL_17;
    if ( a3 )
      goto LABEL_7;
  }
  else if ( a3 )
  {
    goto LABEL_7;
  }
  if ( -[DLWServer supportsMux](self, "supportsMux") )
    goto LABEL_16;
LABEL_7:
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer chain](self, "chain"));
  if ( !-[NSString length](v7, "length") )
  {
    objc_release(v7);
LABEL_16:
    if ( !v6 )
    {
LABEL_18:
      v15 = 0;
      return objc_autoreleaseReturnValue(v15);
    }
LABEL_17:
    objc_release(v3);
    goto LABEL_18;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer chain](self, "chain"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  v10 = -[NSString isEqualToString:](v8, "isEqualToString:", v9);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  if ( v6 )
    objc_release(v3);
  if ( (v10 & 1) != 0 )
    goto LABEL_18;
  v11 = (*((unsigned __int8 *)&self->support + 4) >> 2) & 3;
  if ( v11 == 1 )
    goto LABEL_18;
  if ( v11 == 2 )
  {
    group = self->_group;
    if ( !group )
      return objc_autoreleaseReturnValue(objc_retain(self->_forward));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup policy](group, "policy"));
    v14 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "serverWithChain:", v13));
    objc_release(v14);
    v16 = v13;
  }
  else
  {
    v18 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    chain = self->_chain;
    v23 = 0;
    v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupMatchedPolicy:group:](v18, "lookupMatchedPolicy:group:", chain, &v23));
    v21 = v23;
    v22 = (NSString *)objc_retain(v23);
    objc_release(v18);
    objc_storeStrong((id *)&self->_group, v21);
    if ( objc_msgSend(v20, "length") )
    {
      os_unfair_lock_lock(&self->_lock);
      v15 = objc_retainAutoreleasedReturnValue(-[DLWServer parseChain:](self, "parseChain:", v20));
      os_unfair_lock_unlock(&self->_lock);
    }
    else
    {
      v15 = 0;
      *((_BYTE *)&self->support + 4) = *((_BYTE *)&self->support + 4) & 0xF3 | 4;
    }
    objc_release(v20);
    v16 = v22;
  }
  objc_release(v16);
  return objc_autoreleaseReturnValue(v15);
}
