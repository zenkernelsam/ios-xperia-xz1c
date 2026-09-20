// -[DLWPolicyGroup updateDictionary:] @ 0x10005aaa4
void __cdecl -[DLWPolicyGroup updateDictionary:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x21
  void *v5; // x19
  void *v6; // x22
  NSString *v7; // x0
  NSString *type; // x8
  void *v9; // x22
  NSString *v10; // x0
  NSString *name; // x8
  void *v12; // x22
  void *v13; // x0
  void *v14; // x21
  void *v15; // x1
  __int64 v16; // x1
  void *v17; // x0
  void *v18; // x21
  id v19; // x0
  DLWGroupTester *v20; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("parameters")));
  os_unfair_lock_lock(&self->_lock);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("type")));
  v7 = (NSString *)objc_msgSend(v6, "copy");
  type = self->_type;
  self->_type = v7;
  objc_release(type);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("name")));
  v10 = (NSString *)objc_msgSend(v9, "copy");
  name = self->_name;
  self->_name = v10;
  objc_release(name);
  objc_release(v9);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("items")));
  objc_release(v4);
  v13 = objc_msgSend(v12, "copy");
  v14 = v13;
  if ( v13 )
    v15 = v13;
  else
    v15 = (void *)__NSArray0__;
  objc_storeStrong((id *)&self->items, v15);
  objc_release(v14);
  objc_release(v12);
  if ( v5 )
    v17 = objc_msgSend(v5, "mutableCopy");
  else
    v17 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v16);
  v18 = v17;
  -[DLWPolicyGroup setParameters:](self, "setParameters:", v17);
  objc_release(v18);
  -[DLWPolicyGroup setLastItems:](self, "setLastItems:", 0);
  os_unfair_lock_unlock(&self->_lock);
  v19 = objc_unsafeClaimAutoreleasedReturnValue(-[DLWPolicyGroup freshItems](self, "freshItems"));
  v20 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup tester](self, "tester"));
  -[DLWGroupTester reset](v20, "reset");
  objc_release(v20);
  objc_release(v5);
}
