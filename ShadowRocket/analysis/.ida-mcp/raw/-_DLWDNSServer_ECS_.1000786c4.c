// -[DLWDNSServer ECS] @ 0x1000786c4
id __cdecl -[DLWDNSServer ECS](DLWDNSServer *self, SEL a2)
{
  DLWEDNSClientSubnet *ecs; // x0
  NSDictionary *v4; // x21
  id v5; // x0
  void *v6; // x22
  id v7; // x20
  NSDictionary *v8; // x23
  NSDictionary *v9; // x21
  id v10; // x22
  void *v11; // x23
  DLWEDNSClientSubnet *v12; // x0
  DLWEDNSClientSubnet *v13; // x8

  ecs = self->_ecs;
  if ( !ecs )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("ecs")));
    v6 = v5;
    if ( v5 )
    {
      v7 = objc_retain(v5);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
      v7 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", CFSTR("subnet")));
      objc_release(v8);
    }
    objc_release(v6);
    objc_release(v4);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v10 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("ecs-override")));
    v11 = objc_msgSend(CFSTR("true"), "isEqualToString:", v10);
    objc_release(v10);
    objc_release(v9);
    v12 = -[DLWEDNSClientSubnet initWithString:](objc_alloc(&OBJC_CLASS___DLWEDNSClientSubnet), "initWithString:", v7);
    v13 = self->_ecs;
    self->_ecs = v12;
    objc_release(v13);
    -[DLWEDNSClientSubnet setForced:](self->_ecs, "setForced:", v11);
    objc_release(v7);
    ecs = self->_ecs;
  }
  return objc_retainAutoreleaseReturnValue(ecs);
}
