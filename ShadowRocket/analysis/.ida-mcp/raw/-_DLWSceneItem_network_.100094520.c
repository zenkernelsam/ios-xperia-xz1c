// -[DLWSceneItem network] @ 0x100094520
NSString *__cdecl -[DLWSceneItem network](DLWSceneItem *self, SEL a2)
{
  void *v2; // x8
  void *v4; // x21
  void *v5; // x19
  __CFString *v6; // x21
  NSString *v7; // x20

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend_meta(v2, self, a2));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("network")));
  objc_release(v4);
  if ( objc_msgSend(v5, "length") )
  {
    v6 = objc_retain(v5);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem value](self, "value"));
    if ( -[NSString length](v7, "length") )
    {
      if ( -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("default")) )
      {
        v6 = objc_retain(v7);
      }
      else
      {
        v6 = CFSTR("cellular");
        if ( !-[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("cellular"))
          && !-[NSString hasPrefix:](v7, "hasPrefix:", CFSTR("pdp_ip"))
          && -[NSString rangeOfString:options:](v7, "rangeOfString:options:", CFSTR("SIM:"), 9) == (void *)0x7FFFFFFFFFFFFFFFLL
          && !-[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("5g"))
          && !-[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("4g"))
          && !-[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("3g")) )
        {
          v6 = CFSTR("wlan");
        }
      }
    }
    else
    {
      v6 = &stru_100735290;
    }
    objc_release(v7);
  }
  objc_release(v5);
  return (NSString *)objc_autoreleaseReturnValue(v6);
}
