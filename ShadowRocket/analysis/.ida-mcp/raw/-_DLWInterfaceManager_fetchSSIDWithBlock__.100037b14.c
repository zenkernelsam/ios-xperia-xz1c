// -[DLWInterfaceManager fetchSSIDWithBlock:] @ 0x100037b14
void __cdecl -[DLWInterfaceManager fetchSSIDWithBlock:](DLWInterfaceManager *self, SEL a2, id a3)
{
  void (__fastcall **v4)(_QWORD); // x19
  NSString *ssid; // x0
  CFArrayRef v6; // x0
  CFArrayRef v7; // x21
  const __CFArray *v8; // x22
  void *v9; // x0
  void *v10; // x24
  CFDictionaryRef v11; // x23
  __int64 v12; // x26
  void *v13; // x27
  CFDictionaryRef v14; // x25
  NSString *v15; // x0
  __CFString *v16; // x0
  __CFString *v17; // x22
  __CFString *v18; // x1
  DLWLogger *v19; // x22
  __int128 v20; // [xsp+10h] [xbp-150h] BYREF
  __int128 v21; // [xsp+20h] [xbp-140h]
  __int128 v22; // [xsp+30h] [xbp-130h]
  __int128 v23; // [xsp+40h] [xbp-120h]
  _QWORD v24[5]; // [xsp+58h] [xbp-108h] BYREF
  const __CFArray *v25; // [xsp+80h] [xbp-E0h]
  _BYTE v26[128]; // [xsp+88h] [xbp-D8h] BYREF

  v4 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  if ( -[DLWInterfaceManager isCellular](self, "isCellular") )
  {
    ssid = self->_ssid;
    self->_ssid = (NSString *)&stru_100735290;
    objc_release(ssid);
    v4[2](v4);
  }
  else
  {
    if ( (unsigned int)sub_10051E77C(2, 14, 0, 0) )
    {
      v24[0] = _NSConcreteStackBlock;
      v24[1] = 3254779904LL;
      v24[2] = sub_100037DC0;
      v24[3] = &unk_1007192F8;
      v24[4] = self;
      v25 = objc_retain(v4);
      +[NEHotspotNetwork fetchCurrentWithCompletionHandler:](
        &OBJC_CLASS___NEHotspotNetwork,
        "fetchCurrentWithCompletionHandler:",
        v24);
      v6 = v25;
    }
    else
    {
      v7 = CNCopySupportedInterfaces();
      if ( -[__CFArray count](v7, "count") )
      {
        v22 = 0u;
        v23 = 0u;
        v20 = 0u;
        v21 = 0u;
        v8 = objc_retain(v7);
        v9 = -[__CFArray countByEnumeratingWithState:objects:count:](
               v8,
               "countByEnumeratingWithState:objects:count:",
               &v20,
               v26,
               16);
        if ( v9 )
        {
          v10 = v9;
          v11 = 0;
          v12 = *(_QWORD *)v21;
LABEL_8:
          v13 = 0;
          v14 = v11;
          while ( 1 )
          {
            if ( *(_QWORD *)v21 != v12 )
              objc_enumerationMutation(v8);
            v11 = CNCopyCurrentNetworkInfo(*(CFStringRef *)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)v13));
            objc_release(v14);
            if ( -[__CFDictionary count](v11, "count") )
              break;
            v13 = (char *)v13 + 1;
            v14 = v11;
            if ( v10 == v13 )
            {
              v10 = -[__CFArray countByEnumeratingWithState:objects:count:](
                      v8,
                      "countByEnumeratingWithState:objects:count:",
                      &v20,
                      v26,
                      16);
              if ( v10 )
                goto LABEL_8;
              break;
            }
          }
        }
        else
        {
          v11 = 0;
        }
        objc_release(v8);
        v16 = objc_retainAutoreleasedReturnValue(-[__CFDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", kCNNetworkInfoKeySSID));
        v17 = v16;
        if ( v16 )
          v18 = v16;
        else
          v18 = &stru_100735290;
        objc_storeStrong((id *)&self->_ssid, v18);
        objc_release(v17);
        v15 = (NSString *)v11;
      }
      else
      {
        v15 = self->_ssid;
        self->_ssid = (NSString *)&stru_100735290;
      }
      objc_release(v15);
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v19,
          "log:format:",
          3,
          CFSTR("network manager network copy captive network ssid => %@"),
          self->_ssid);
        objc_release(v19);
      }
      v4[2](v4);
      v6 = v7;
    }
    objc_release(v6);
  }
  objc_release(v4);
}
