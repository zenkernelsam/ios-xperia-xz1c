// -[DLWServerObfsParameters parseDictionary:] @ 0x100028ec4
void __cdecl -[DLWServerObfsParameters parseDictionary:](DLWServerObfsParameters *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  void *v6; // x0
  void *v7; // x21
  void *v8; // x21
  NSString *v9; // x0
  NSString *host; // x8
  void *v11; // x21
  void *v12; // x22
  void *v13; // x23
  id v14; // x21
  void *v15; // x23
  void *v16; // x22
  NSDictionary *v17; // x0
  NSDictionary *v18; // x8
  NSDictionary *v19; // x0
  void *v20; // x21
  void *v21; // x22
  unsigned int v22; // w23
  NSDictionary *v23; // x22
  void *v24; // x1
  NSDictionary *options; // x23
  NSDictionary *v26; // x20
  _QWORD v27[5]; // [xsp+0h] [xbp-D0h] BYREF
  id v28; // [xsp+28h] [xbp-A8h]
  id v29; // [xsp+30h] [xbp-A0h]
  char v30; // [xsp+38h] [xbp-98h]
  _QWORD v31[6]; // [xsp+40h] [xbp-90h] BYREF
  __int64 v32; // [xsp+70h] [xbp-60h] BYREF
  __int64 *v33; // [xsp+78h] [xbp-58h]
  __int64 v34; // [xsp+80h] [xbp-50h]
  __int64 (__fastcall *v35)(); // [xsp+88h] [xbp-48h]
  __int64 (__fastcall *v36)(); // [xsp+90h] [xbp-40h]
  NSDictionary *v37; // [xsp+98h] [xbp-38h]

  v4 = objc_retain(a3);
  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 && objc_msgSend(v4, "count") )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("headers")));
    if ( v6 )
    {
      objc_release(v6);
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("options")));
      objc_release(v7);
      if ( !v7 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
        v21 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
        v22 = (unsigned int)objc_msgSend(
                              (id)objc_opt_class(self),
                              "treatsLegacyDictionaryAsHeadersForObfs:",
                              self->_obfs);
        v27[0] = _NSConcreteStackBlock;
        v27[1] = 3254779904LL;
        v27[2] = sub_1000292F4;
        v27[3] = &unk_100719100;
        v27[4] = self;
        v23 = objc_retain(v21);
        v28 = v23;
        v30 = v22;
        v14 = objc_retain(v20);
        v29 = v14;
        objc_msgSend(v4, "enumerateKeysAndObjectsUsingBlock:", v27);
        if ( v22 )
          v24 = v14;
        else
          v24 = (void *)__NSDictionary0__;
        objc_storeStrong((id *)&self->_headers, v24);
        options = self->_options;
        self->_options = v23;
        v26 = objc_retain(v23);
        objc_release(options);
        objc_release(v29);
        objc_release(v28);
        v19 = v26;
LABEL_9:
        objc_release(v19);
        objc_release(v14);
        goto LABEL_10;
      }
    }
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("host")));
    v9 = (NSString *)objc_retainAutoreleasedReturnValue((id)sub_1000289F4(v8));
    host = self->_host;
    self->_host = v9;
    objc_release(host);
    objc_release(v8);
    v11 = (void *)objc_opt_class(self);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("headers")));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "normalizedStringDictionary:", v12));
    v14 = objc_msgSend(v13, "mutableCopy");
    objc_release(v13);
    objc_release(v12);
    v32 = 0;
    v33 = &v32;
    v34 = 0x3032000000LL;
    v35 = sub_100029214;
    v36 = sub_100029224;
    v37 = 0;
    v31[0] = _NSConcreteStackBlock;
    v31[1] = 3254779904LL;
    v31[2] = sub_10002922C;
    v31[3] = &unk_1007190D0;
    v31[4] = self;
    v31[5] = &v32;
    objc_msgSend(v14, "enumerateKeysAndObjectsUsingBlock:", v31);
    if ( v33[5] )
      objc_msgSend(v14, "removeObjectForKey:");
    objc_storeStrong((id *)&self->_headers, v14);
    v15 = (void *)objc_opt_class(self);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("options")));
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "normalizedOptionsDictionary:", v16));
    v18 = self->_options;
    self->_options = v17;
    objc_release(v18);
    objc_release(v16);
    _Block_object_dispose(&v32, 8);
    v19 = v37;
    goto LABEL_9;
  }
LABEL_10:
  objc_release(v4);
}
