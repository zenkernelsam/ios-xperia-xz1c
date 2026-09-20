// -[DLWPolicyGroup initWithCoder:] @ 0x100059d60
DLWPolicyGroup *__cdecl -[DLWPolicyGroup initWithCoder:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x19
  DLWPolicyGroup *v5; // x20
  __CFString *v6; // x21
  __CFString *v7; // x22
  const __CFString *v8; // x2
  const __CFString *v9; // x2
  __int64 v10; // x24
  NSSet *v11; // x23
  void *v12; // x24
  NSArray *v13; // x0
  NSArray *items; // x8
  __int64 v15; // x26
  __int64 v16; // x27
  NSSet *v17; // x25
  void *v18; // x26
  id v19; // x27

  v4 = objc_retain(a3);
  v5 = -[DLWPolicyGroup init](self, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClass:forKey:", objc_opt_class(&OBJC_CLASS___NSString), CFSTR("type")));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClass:forKey:", objc_opt_class(&OBJC_CLASS___NSString), CFSTR("name")));
    if ( v6 )
      v8 = v6;
    else
      v8 = CFSTR("select");
    -[DLWPolicyGroup setType:](v5, "setType:", v8);
    if ( v7 )
      v9 = v7;
    else
      v9 = &stru_100735290;
    -[DLWPolicyGroup setName:](v5, "setName:", v9);
    v10 = objc_opt_class(&OBJC_CLASS___NSArray);
    v11 = objc_retainAutoreleasedReturnValue(
            +[NSSet setWithObjects:](
              &OBJC_CLASS___NSSet,
              "setWithObjects:",
              v10,
              objc_opt_class(&OBJC_CLASS___NSString),
              0));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClasses:forKey:", v11, CFSTR("items")));
    v13 = (NSArray *)objc_retainAutoreleasedReturnValue(
                       +[DLWPolicyGroup stringItemsFromObject:](
                         &OBJC_CLASS___DLWPolicyGroup,
                         "stringItemsFromObject:",
                         v12));
    items = v5->items;
    v5->items = v13;
    objc_release(items);
    v15 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    v16 = objc_opt_class(&OBJC_CLASS___NSString);
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSSet setWithObjects:](
              &OBJC_CLASS___NSSet,
              "setWithObjects:",
              v15,
              v16,
              objc_opt_class(&OBJC_CLASS___NSNumber),
              0));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "decodeObjectOfClasses:forKey:", v17, CFSTR("parameters")));
    v19 = objc_retainAutoreleasedReturnValue(+[DLWPolicyGroup parametersFromObject:](&OBJC_CLASS___DLWPolicyGroup, "parametersFromObject:", v18));
    -[DLWPolicyGroup setParameters:](v5, "setParameters:", v19);
    objc_release(v19);
    objc_release(v18);
    objc_release(v17);
    objc_release(v12);
    objc_release(v11);
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v4);
  return v5;
}
