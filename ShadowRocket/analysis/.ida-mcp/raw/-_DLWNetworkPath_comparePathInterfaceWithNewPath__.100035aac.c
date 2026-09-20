// -[DLWNetworkPath comparePathInterfaceWithNewPath:] @ 0x100035aac
bool __cdecl -[DLWNetworkPath comparePathInterfaceWithNewPath:](DLWNetworkPath *self, SEL a2, id a3)
{
  NSObject *v4; // x19
  NSString *v5; // x21
  NSUInteger v6; // x22
  char v7; // w21
  _QWORD v9[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v10; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v11; // [xsp+38h] [xbp-38h]
  __int64 v12; // [xsp+40h] [xbp-30h]
  char v13; // [xsp+48h] [xbp-28h]

  v4 = (NSObject *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath interfaceName](self, "interfaceName"));
  v6 = -[NSString length](v5, "length");
  objc_release(v5);
  if ( v6 )
  {
    v7 = 1;
    if ( nw_path_uses_interface_type(v4, (nw_interface_type_t)-[DLWNetworkPath type](self, "type")) )
    {
      v10 = 0;
      v11 = &v10;
      v12 = 0x2020000000LL;
      v13 = 1;
      v9[0] = _NSConcreteStackBlock;
      v9[1] = 3254779904LL;
      v9[2] = sub_100035BBC;
      v9[3] = &unk_100719268;
      v9[4] = self;
      v9[5] = &v10;
      nw_path_enumerate_interfaces(v4, v9);
      v7 = *((_BYTE *)v11 + 24);
      _Block_object_dispose(&v10, 8);
    }
  }
  else
  {
    v7 = 1;
  }
  objc_release(v4);
  return v7 & 1;
}
