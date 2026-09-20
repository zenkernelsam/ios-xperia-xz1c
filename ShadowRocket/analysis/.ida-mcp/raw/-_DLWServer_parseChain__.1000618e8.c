// -[DLWServer parseChain:] @ 0x1000618e8
id __cdecl -[DLWServer parseChain:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x22
  void *v6; // x20
  void *v7; // x22
  NSString *v8; // x23
  void *v9; // x24
  NSString *v10; // x25
  unsigned int v11; // w26
  DLWLogger *v12; // x22
  NSUInteger v13; // x0
  __int64 v14; // x8
  __int64 v15; // x24
  NSString *chain; // x25
  DLWPolicyGroup *group; // x26
  void *v18; // x23
  id v19; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "_serverWithChain:", v4));
  objc_release(v5);
  if ( !v6 )
    goto LABEL_4;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
  if ( ((unsigned int)objc_msgSend(v7, "isEqualToString:", v8) & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "port"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer port](self, "port"));
    v11 = (unsigned int)objc_msgSend(v9, "isEqualToString:", v10);
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
    if ( v11 )
    {
LABEL_4:
      if ( byte_100804E10 == 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v13 = -[NSString length](self->_title, "length");
        v14 = 256;
        if ( !v13 )
          v14 = 280;
        v15 = *(__int64 *)((char *)&self->super.isa + v14);
        chain = self->_chain;
        if ( self->_group )
          group = self->_group;
        else
          group = (DLWPolicyGroup *)CFSTR("PROXY");
        if ( v6 )
        {
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "localizedDescription"));
          -[DLWLogger log:format:](
            v12,
            "log:format:",
            3,
            CFSTR("server manager <%@> lookup proxy pass => %@ chain => %@ group => %@ forward => %@"),
            v15,
            chain,
            v4,
            group,
            v18);
          objc_release(v18);
        }
        else
        {
          -[DLWLogger log:format:](
            v12,
            "log:format:",
            3,
            CFSTR("server manager <%@> lookup proxy pass => %@ chain => %@ group => %@ forward => %@"),
            v15,
            chain,
            v4,
            group,
            &stru_100735290);
        }
        objc_release(v12);
      }
      v19 = 0;
      *((_BYTE *)&self->support + 4) = *((_BYTE *)&self->support + 4) & 0xF3 | 4;
      goto LABEL_19;
    }
  }
  else
  {
    objc_release(v8);
    objc_release(v7);
  }
  *((_BYTE *)&self->support + 4) = *((_BYTE *)&self->support + 4) & 0xF3 | 8;
  if ( !self->_group )
    objc_storeStrong((id *)&self->_forward, v6);
  v19 = objc_retain(v6);
LABEL_19:
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v19);
}
