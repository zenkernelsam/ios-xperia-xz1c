// -[DLWScriptItem pattern] @ 0x1000065fc
id __cdecl -[DLWScriptItem pattern](DLWScriptItem *self, SEL a2)
{
  unsigned int v3; // w20
  NSDictionary *v4; // x0
  NSDictionary *v5; // x19
  __CFString *v6; // x0
  __CFString *v7; // x20
  __CFString *v8; // x0
  __CFString *v9; // x0
  __CFString *v10; // x21
  NSDictionary *v12; // x22
  __CFString *v13; // x0
  __CFString *v14; // x23

  v3 = -[DLWScriptItem isCron](self, "isCron");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v5 = v4;
  if ( !v3 )
  {
    v9 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("pattern")));
    v7 = v9;
    if ( !v9 )
      v9 = &stru_100735290;
    v8 = objc_retain(v9);
    goto LABEL_7;
  }
  v6 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("cronexpr")));
  v7 = v6;
  if ( v6 )
  {
    v8 = objc_retain(v6);
    v7 = v8;
LABEL_7:
    v10 = v8;
    goto LABEL_8;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem kv](self, "kv"));
  v13 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v12, "objectForKeyedSubscript:", CFSTR("cronexp")));
  v14 = v13;
  if ( !v13 )
    v13 = &stru_100735290;
  v10 = objc_retain(v13);
  objc_release(v14);
  objc_release(v12);
LABEL_8:
  objc_release(v7);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v10);
}
