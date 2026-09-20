// -[DLWRuleManager resolvePtrWithDomain:] @ 0x1000920dc
id __cdecl -[DLWRuleManager resolvePtrWithDomain:](DLWRuleManager *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  unsigned int v5; // w0
  void *v6; // x0
  void *v7; // x20

  if ( self->_useLocalHostItemForProxy )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupAddrressWithDomain:](self, "lookupAddrressWithDomain:", a3));
    v4 = v3;
    if ( v3 )
    {
      v5 = (unsigned int)objc_msgSend(v3, "type");
      if ( v5 == 1 )
      {
        v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "queryValue"));
        goto LABEL_9;
      }
      if ( !v5 )
      {
        v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "ptr"));
LABEL_9:
        v7 = v6;
        goto LABEL_10;
      }
    }
    v7 = 0;
LABEL_10:
    objc_release(v4);
    return objc_autoreleaseReturnValue(v7);
  }
  v7 = 0;
  return objc_autoreleaseReturnValue(v7);
}
