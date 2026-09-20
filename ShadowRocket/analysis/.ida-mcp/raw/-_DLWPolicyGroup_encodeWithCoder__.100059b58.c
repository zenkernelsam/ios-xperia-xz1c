// -[DLWPolicyGroup encodeWithCoder:] @ 0x100059b58
void __cdecl -[DLWPolicyGroup encodeWithCoder:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *type; // x20
  __int64 v6; // x0
  __CFString *v7; // x20
  NSString *name; // x21
  __int64 v9; // x0
  __CFString *v10; // x21
  id v11; // x22
  id v12; // x23
  void *v13; // x24
  __int64 v14; // x0
  _BOOL4 v15; // w27
  void *v16; // x25
  unsigned int v17; // w26
  id v18; // x2

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  type = self->_type;
  v6 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(type, v6) & 1) != 0 )
    v7 = (__CFString *)-[NSString copy](self->_type, "copy");
  else
    v7 = CFSTR("select");
  name = self->_name;
  v9 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(name, v9) & 1) != 0 )
    v10 = (__CFString *)-[NSString copy](self->_name, "copy");
  else
    v10 = &stru_100735290;
  v11 = objc_retainAutoreleasedReturnValue(+[DLWPolicyGroup stringItemsFromObject:](&OBJC_CLASS___DLWPolicyGroup, "stringItemsFromObject:", self->items));
  v12 = objc_retainAutoreleasedReturnValue(
          +[DLWPolicyGroup parametersFromObject:](
            &OBJC_CLASS___DLWPolicyGroup,
            "parametersFromObject:",
            self->_parameters));
  os_unfair_lock_unlock(&self->_lock);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", CFSTR("policy-regex-filter")));
  v14 = objc_opt_class(&OBJC_CLASS___NSString);
  v15 = (objc_opt_isKindOfClass(v13, v14) & 1) == 0 || objc_msgSend(v13, "length") == 0;
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", CFSTR("use")));
  v17 = (unsigned int)objc_msgSend(v16, "isEqual:", CFSTR("true"));
  objc_release(v16);
  objc_msgSend(v4, "encodeObject:forKey:", v7, CFSTR("type"));
  objc_msgSend(v4, "encodeObject:forKey:", v10, CFSTR("name"));
  if ( ((v15 | v17) & 1) != 0 )
    v18 = v11;
  else
    v18 = (id)__NSArray0__;
  objc_msgSend(v4, "encodeObject:forKey:", v18, CFSTR("items"));
  objc_msgSend(v4, "encodeObject:forKey:", v12, CFSTR("parameters"));
  objc_release(v4);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  objc_release(v7);
}
