// -[DLWIPRoute addObject:] @ 0x1001da6c0
void __cdecl -[DLWIPRoute addObject:](DLWIPRoute *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  NSMutableArray *v6; // x0
  __int64 v7; // x0
  NSMutableArray *v8; // x20

  v4 = objc_retain(a3);
  v5 = objc_opt_class(&OBJC_CLASS___NEIPv4Route);
  if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWIPRoute IPv4Routes](self, "IPv4Routes"));
LABEL_5:
    v8 = v6;
    -[NSMutableArray addObject:](v6, "addObject:", v4);
    objc_release(v8);
    goto LABEL_6;
  }
  v7 = objc_opt_class(&OBJC_CLASS___NEIPv6Route);
  if ( (objc_opt_isKindOfClass(v4, v7) & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWIPRoute IPv6Routes](self, "IPv6Routes"));
    goto LABEL_5;
  }
LABEL_6:
  objc_release(v4);
}
