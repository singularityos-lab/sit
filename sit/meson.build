subdir('a11y')
subdir('deprecated')
subdir('inspector')
subdir('media')
subdir('print')

sit_cargs = [
  '-DSIT_COMPILATION',
  '-DG_LOG_DOMAIN="Sit"',
  '-DSIT_PRINT_BACKEND_ENABLE_UNSUPPORTED',
  '-DSIT_BINARY_VERSION="@0@"'.format(sit_binary_version),
  '-DSIT_HOST="@0@"'.format(host_machine.system()),
  '-DSIT_DATA_PREFIX="@0@"'.format(sit_prefix),
]

# List of sources that do not contain public API, and should not be
# introspected
sit_private_sources = files([
  'fnmatch.c',
  'gdktextureutils.c',
  'gsettings-mapping.c',
  'sitaccessibleattributeset.c',
  'sitaccessiblevaluestatic.c',
  'sitactionhelper.c',
  'sitactionmuxer.c',
  'sitactionobservable.c',
  'sitactionobserver.c',
  'sitallocatedbitmask.c',
  'sitapplicationaccels.c',
  'sitapplicationimpl.c',
  'sitbookmarksmanager.c',
  'sitbuilder-menus.c',
  'sitbuilderprecompile.c',
  'sitbuiltinicon.c',
  'sitcolorplane.c',
  'sitcolorpicker.c',
  'sitcolorpickerkwin.c',
  'sitcolorpickerportal.c',
  'sitcolorpickershell.c',
  'sitcolorscale.c',
  'sitcolorswatch.c',
  'sitcolumnviewcellwidget.c',
  'sitcolumnviewrowwidget.c',
  'sitcolumnviewtitle.c',
  'sitconstraintexpression.c',
  'sitconstraintsolver.c',
  'sitconstraintvflparser.c',
  'sitcssanimatedstyle.c',
  'sitcssanimation.c',
  'sitcssarrayvalue.c',
  'sitcssbgsizevalue.c',
  'sitcssbordervalue.c',
  'sitcsscalcvalue.c',
  'sitcsscolor.c',
  'sitcsscolorvalue.c',
  'sitcsscornervalue.c',
  'sitcsscustompropertypool.c',
  'sitcssdimensionvalue.c',
  'sitcssdynamic.c',
  'sitcsseasevalue.c',
  'sitcssenumvalue.c',
  'sitcssfiltervalue.c',
  'sitcssfontfeaturesvalue.c',
  'sitcssfontvariationsvalue.c',
  'sitcssimage.c',
  'sitcssimageconic.c',
  'sitcssimagecrossfade.c',
  'sitcssimagefallback.c',
  'sitcssimageicontheme.c',
  'sitcssimageinvalid.c',
  'sitcssimagelinear.c',
  'sitcssimagepaintable.c',
  'sitcssimageradial.c',
  'sitcssimagerecolor.c',
  'sitcssimagescaled.c',
  'sitcssimageurl.c',
  'sitcssimagevalue.c',
  'sitcssinheritvalue.c',
  'sitcssinitialvalue.c',
  'sitcsskeyframes.c',
  'sitcsslineheightvalue.c',
  'sitcsslookup.c',
  'sitcssmediaquery.c',
  'sitcssnode.c',
  'sitcssnodedeclaration.c',
  'sitcssnodestylecache.c',
  'sitcssnumbervalue.c',
  'sitcsspalettevalue.c',
  'sitcsspositionvalue.c',
  'sitcssreferencevalue.c',
  'sitcssrepeatvalue.c',
  'sitcssselector.c',
  'sitcssshadowvalue.c',
  'sitcssshorthandproperty.c',
  'sitcssshorthandpropertyimpl.c',
  'sitcssstaticstyle.c',
  'sitcssstringvalue.c',
  'sitcssstyle.c',
  'sitcssstylechange.c',
  'sitcssstyleproperty.c',
  'sitcssstylepropertyimpl.c',
  'sitcsstransformvalue.c',
  'sitcsstransientnode.c',
  'sitcsstransition.c',
  'sitcsstypes.c',
  'sitcssunsetvalue.c',
  'sitcssvalue.c',
  'sitcssvariableset.c',
  'sitcsswidgetnode.c',
  'sitdrop.c',
  'sitfilechooserentry.c',
  'sitfilechoosererrorstack.c',
  'sitfilechoosernativeportal.c',
  'sitfilechooserutils.c',
  'sitfilechoosercell.c',
  'sitfilesystemmodel.c',
  'sitfilethumbnail.c',
  'sitfontfilter.c',
  'sitgizmo.c',
  'siticoncache.c',
  'siticoncachevalidator.c',
  'siticonhelper.c',
  'sitjoinedmenu.c',
  'sitkineticscrolling.c',
  'sitmagnifier.c',
  'sitmenusectionbox.c',
  'sitmenutracker.c',
  'sitmenutrackeritem.c',
  'sitpanedhandle.c',
  'sitpango.c',
  'sitpathbar.c',
  'sitplacessidebar.c',
  'sitplacesview.c',
  'sitplacesviewrow.c',
  'sitpointerfocus.c',
  'sitpopovercontent.c',
  'sitprivate.c',
  'sitprogresstracker.c',
  'sitrbtree.c',
  'sitquery.c',
  'sitscaler.c',
  'sitsearchengine.c',
  'sitsearchenginemodel.c',
  'sitsearchenginesit.c',
  'sitsecurememory.c',
  'sitsizerequestcache.c',
  'sitsortkeys.c',
  'sitstringpair.c',
  'sitstyleanimation.c',
  'sitstylecascade.c',
  'sitstyleproperty.c',
  'sittextencoding.c',
  'sittexthistory.c',
  'sittextviewchild.c',
  'timsort/sittimsort.c',
  'sittrashmonitor.c',
])

# List of files that contain public API, and should be introspected
sit_public_sources = files([
  'gskpango.c',
  'sitaboutdialog.c',
  'sitaccelgroup.c',
  'sitaccessible.c',
  'sitaccessiblerange.c',
  'sitaccessiblehypertext.c',
  'sitaccessibletext.c',
  'sitaccessiblevalue.c',
  'sitactionable.c',
  'sitactionbar.c',
  'sitadjustment.c',
  'sitalertdialog.c',
  'sitapplication.c',
  'sitapplicationwindow.c',
  'sitaspectframe.c',
  'sitatcontext.c',
  'sitbinlayout.c',
  'sitbitset.c',
  'sitboolfilter.c',
  'sitbookmarklist.c',
  'sitborder.c',
  'sitboxlayout.c',
  'sitbox.c',
  'sitbuildable.c',
  'sitbuilder.c',
  'sitbuilderlistitemfactory.c',
  'sitbuilderparser.c',
  'sitbuilderscope.c',
  'sitbutton.c',
  'sitcalendar.c',
  'sitcenterbox.c',
  'sitcenterlayout.c',
  'sitcheckbutton.c',
  'sitcoloreditor.c',
  'sitcolorchooserdialog.c',
  'sitcolorchooserwidget.c',
  'sitcolordialog.c',
  'sitcolordialogbutton.c',
  'sitcolorutils.c',
  'sitcolumnview.c',
  'sitcolumnviewcell.c',
  'sitcolumnviewcolumn.c',
  'sitcolumnviewrow.c',
  'sitcolumnviewsorter.c',
  'sitcomposetable.c',
  'sitconstraintguide.c',
  'sitconstraintlayout.c',
  'sitconstraint.c',
  'sitcssprovider.c',
  'sitcustomfilter.c',
  'sitcustomlayout.c',
  'sitcustomsorter.c',
  'sitdialogerror.c',
  'sitdirectorylist.c',
  'sitdragicon.c',
  'sitdragsource.c',
  'sitdrawingarea.c',
  'sitdropcontrollermotion.c',
  'sitdroptarget.c',
  'sitdroptargetasync.c',
  'sitdropdown.c',
  'siteditable.c',
  'siteditablelabel.c',
  'sitemojichooser.c',
  'sitemojicompletion.c',
  'sitentry.c',
  'sitentrybuffer.c',
  'siteventcontroller.c',
  'siteventcontrollerfocus.c',
  'siteventcontrollerkey.c',
  'siteventcontrollerlegacy.c',
  'siteventcontrollermotion.c',
  'siteventcontrollerscroll.c',
  'sitexpander.c',
  'sitexpression.c',
  'sitfilechooserdialog.c',
  'sitfilechoosernative.c',
  'sitfilechooserwidget.c',
  'sitfiledialog.c',
  'sitfilefilter.c',
  'sitfilelauncher.c',
  'sitfilter.c',
  'sitfilterlistmodel.c',
  'sitfixed.c',
  'sitfixedlayout.c',
  'sitflattenlistmodel.c',
  'sitflowbox.c',
  'sitfontchooserdialog.c',
  'sitfontchooserutils.c',
  'sitfontchooserwidget.c',
  'sitfontdialog.c',
  'sitfontdialogbutton.c',
  'sitframe.c',
  'sitgesture.c',
  'sitgesturedrag.c',
  'sitgesturelongpress.c',
  'sitgestureclick.c',
  'sitgesturepan.c',
  'sitgesturerotate.c',
  'sitgesturesingle.c',
  'sitgesturestylus.c',
  'sitgestureswipe.c',
  'sitgesturezoom.c',
  'sitglarea.c',
  'sitgraphicsoffload.c',
  'sitgrid.c',
  'sitgridlayout.c',
  'sitgridview.c',
  'sitheaderbar.c',
  'siticonpaintable.c',
  'siticontheme.c',
  'sitimage.c',
  'sitimagedefinition.c',
  'sitimcontext.c',
  'sitimcontextsimple.c',
  'sitimmodule.c',
  'sitimmulticontext.c',
  'sitinscription.c',
  'sitlabel.c',
  'sitlayershell.c',
  'sitlayoutchild.c',
  'sitlayoutmanager.c',
  'sitlevelbar.c',
  'sitlistbase.c',
  'sitlinkbutton.c',
  'sitlistbox.c',
  'sitlistfactorywidget.c',
  'sitlistheader.c',
  'sitlistheaderbase.c',
  'sitlistheaderwidget.c',
  'sitlistitem.c',
  'sitlistitembase.c',
  'sitlistitemfactory.c',
  'sitlistitemmanager.c',
  'sitlistitemwidget.c',
  'sitlistlistmodel.c',
  'sitlistview.c',
  'sitmain.c',
  'sitmaplistmodel.c',
  'sitmediacontrols.c',
  'sitmediafile.c',
  'sitmediastream.c',
  'sitmenubutton.c',
  'sitmessagedialog.c',
  'sitmodelbutton.c',
  'sitmodules.c',
  'sitmountoperation.c',
  'sitmultifilter.c',
  'sitmultiselection.c',
  'sitmultisorter.c',
  'sitnativedialog.c',
  'sitnomediafile.c',
  'sitnoselection.c',
  'sitnotebook.c',
  'sitnumericsorter.c',
  'sitorientable.c',
  'sitoverlay.c',
  'sitoverlaylayout.c',
  'sitpadcontroller.c',
  'sitpaned.c',
  'sitpasswordentry.c',
  'sitpasswordentrybuffer.c',
  'sitpicture.c',
  'sitpopover.c',
  'sitpopoverbin.c',
  'sitpopovermenu.c',
  'sitpopovermenubar.c',
  'sitprintdialog.c',
  'sitprogressbar.c',
  'sitpropertylookuplistmodel.c',
  'sitrange.c',
  'sitrecentmanager.c',
  'sitrenderbackground.c',
  'sitrenderborder.c',
  'sitrendericon.c',
  'sitrenderlayout.c',
  'sitrendernodepaintable.c',
  'sitrevealer.c',
  'sitroot.c',
  'sitnative.c',
  'sitroundedbox.c',
  'sitscale.c',
  'sitscalebutton.c',
  'sitscrollable.c',
  'sitscrollbar.c',
  'sitscrollinfo.c',
  'sitscrolledwindow.c',
  'sitsearchbar.c',
  'sitsearchentry.c',
  'sitsectionmodel.c',
  'sitselectionfiltermodel.c',
  'sitselectionmodel.c',
  'sitseparator.c',
  'sitsettings.c',
  'sitshortcut.c',
  'sitshortcutaction.c',
  'sitshortcutcontroller.c',
  'sitshortcutmanager.c',
  'sitshortcuttrigger.c',
  'sitsidebarrow.c',
  'sitsignallistitemfactory.c',
  'sitsingleselection.c',
  'sitsizegroup.c',
  'sitsizerequest.c',
  'sitslicelistmodel.c',
  'sitsnapshot.c',
  'sitsorter.c',
  'sitsortlistmodel.c',
  'sitspinbutton.c',
  'sitspinner.c',
  'sitstack.c',
  'sitstacksidebar.c',
  'sitstackswitcher.c',
  'sitstringfilter.c',
  'sitstringlist.c',
  'sitstringsorter.c',
  'sitstyleprovider.c',
  'sitsvg.c',
  'sitswitch.c',
  'sitsymbolicpaintable.c',
  'sittestatcontext.c',
  'sittestutils.c',
  'sittext.c',
  'sittextattributes.c',
  'sittextbtree.c',
  'sittextbuffer.c',
  'sittextchild.c',
  'sittexthandle.c',
  'sittextiter.c',
  'sittextlayout.c',
  'sittextlinedisplaycache.c',
  'sittextmark.c',
  'sittextsegment.c',
  'sittexttag.c',
  'sittexttagtable.c',
  'sittexttypes.c',
  'sittextutil.c',
  'sittextview.c',
  'sittogglebutton.c',
  'sittooltip.c',
  'sittooltipwindow.c',
  'sittreeexpander.c',
  'sittreelistmodel.c',
  'sittreelistrowsorter.c',
  'siturilauncher.c',
  'sitversion.c',
  'sitvideo.c',
  'sitviewport.c',
  'sitwidget.c',
  'sitwidgetfocus.c',
  'sitwidgetpaintable.c',
  'sitwindow.c',
  'sitwindowcontrols.c',
  'sitwindowgroup.c',
  'sitwindowhandle.c',
])

sit_public_sources += sit_print_sources
sit_private_sources += print_backend_sources

sit_private_type_headers = files([
  'sitcsstypesprivate.h',
  'sitenumsprivate.h',
  'sitfontfilterprivate.h',
  'sittexthandleprivate.h',
  'sitplacessidebarprivate.h',
])

sit_public_headers = files([
  'sitaboutdialog.h',
  'sitaccelgroup.h',
  'sitaccessible.h',
  'sitaccessiblehypertext.h',
  'sitaccessiblerange.h',
  'sitaccessibletext.h',
  'sitactionable.h',
  'sitactionbar.h',
  'sitadjustment.h',
  'sitalertdialog.h',
  'sitapplication.h',
  'sitapplicationwindow.h',
  'sitaspectframe.h',
  'sitatcontext.h',
  'sitbinlayout.h',
  'sitbitset.h',
  'sitbookmarklist.h',
  'sitboolfilter.h',
  'sitborder.h',
  'sitbox.h',
  'sitboxlayout.h',
  'sitbuildable.h',
  'sitbuilder.h',
  'sitbuilderlistitemfactory.h',
  'sitbuilderscope.h',
  'sitbutton.h',
  'sitcalendar.h',
  'sitcenterbox.h',
  'sitcenterlayout.h',
  'sitcheckbutton.h',
  'sitcolordialog.h',
  'sitcolordialogbutton.h',
  'sitcolorutils.h',
  'sitcolumnview.h',
  'sitcolumnviewcell.h',
  'sitcolumnviewcolumn.h',
  'sitcolumnviewrow.h',
  'sitcolumnviewsorter.h',
  'sitconstraintguide.h',
  'sitconstraintlayout.h',
  'sitconstraint.h',
  'sitcssprovider.h',
  'sitcustomfilter.h',
  'sitcustomlayout.h',
  'sitcustomsorter.h',
  'sitdebug.h',
  'sitdialogerror.h',
  'sitdirectorylist.h',
  'sitdragicon.h',
  'sitdragsource.h',
  'sitdrawingarea.h',
  'sitdropcontrollermotion.h',
  'sitdroptarget.h',
  'sitdroptargetasync.h',
  'sitdropdown.h',
  'siteditable.h',
  'siteditablelabel.h',
  'sitemojichooser.h',
  'sitentry.h',
  'sitentrybuffer.h',
  'sitenums.h',
  'siteventcontroller.h',
  'siteventcontrollerfocus.h',
  'siteventcontrollerkey.h',
  'siteventcontrollerscroll.h',
  'siteventcontrollermotion.h',
  'siteventcontrollerlegacy.h',
  'sitexpander.h',
  'sitexpression.h',
  'sitfiledialog.h',
  'sitfilefilter.h',
  'sitfilelauncher.h',
  'sitfilter.h',
  'sitfilterlistmodel.h',
  'sitfixed.h',
  'sitfixedlayout.h',
  'sitflattenlistmodel.h',
  'sitflowbox.h',
  'sitfontdialog.h',
  'sitfontdialogbutton.h',
  'sitframe.h',
  'sitgesture.h',
  'sitgesturedrag.h',
  'sitgesturelongpress.h',
  'sitgestureclick.h',
  'sitgesturepan.h',
  'sitgesturerotate.h',
  'sitgesturesingle.h',
  'sitgesturestylus.h',
  'sitgestureswipe.h',
  'sitgesturezoom.h',
  'sitglarea.h',
  'sitgraphicsoffload.h',
  'sitgrid.h',
  'sitgridlayout.h',
  'sitgridview.h',
  'sitheaderbar.h',
  'siticontheme.h',
  'siticonpaintable.h',
  'sitimage.h',
  'sitimcontext.h',
  'sitimcontextsimple.h',
  'sitimmodule.h',
  'sitimmulticontext.h',
  'sitinscription.h',
  'sitlabel.h',
  'sitlayershell.h',
  'sitlayoutchild.h',
  'sitlayoutmanager.h',
  'sitlevelbar.h',
  'sitlinkbutton.h',
  'sitlistbase.h',
  'sitlistbox.h',
  'sitlistheader.h',
  'sitlistitem.h',
  'sitlistitemfactory.h',
  'sitlistview.h',
  'sitmain.h',
  'sitmaplistmodel.h',
  'sitmediacontrols.h',
  'sitmediafile.h',
  'sitmediastream.h',
  'sitmenubutton.h',
  'sitmountoperation.h',
  'sitmultifilter.h',
  'sitmultiselection.h',
  'sitmultisorter.h',
  'sitnative.h',
  'sitnativedialog.h',
  'sitnoselection.h',
  'sitnotebook.h',
  'sitnumericsorter.h',
  'sitorientable.h',
  'sitoverlay.h',
  'sitoverlaylayout.h',
  'sitpadcontroller.h',
  'sitpaned.h',
  'sitpasswordentry.h',
  'sitpasswordentrybuffer.h',
  'sitpicture.h',
  'sitpopover.h',
  'sitpopoverbin.h',
  'sitpopovermenu.h',
  'sitpopovermenubar.h',
  'sitprintdialog.h',
  'sitprogressbar.h',
  'sitrange.h',
  'sitrecentmanager.h',
  'sitrevealer.h',
  'sitroot.h',
  'sitscale.h',
  'sitscalebutton.h',
  'sitscrollable.h',
  'sitscrollbar.h',
  'sitscrollinfo.h',
  'sitscrolledwindow.h',
  'sitsearchbar.h',
  'sitsearchentry.h',
  'sitsectionmodel.h',
  'sitselectionfiltermodel.h',
  'sitselectionmodel.h',
  'sitseparator.h',
  'sitsettings.h',
  'sitshortcut.h',
  'sitshortcutaction.h',
  'sitshortcutcontroller.h',
  'sitshortcutmanager.h',
  'sitshortcuttrigger.h',
  'sitsignallistitemfactory.h',
  'sitsingleselection.h',
  'sitsizegroup.h',
  'sitsizerequest.h',
  'sitslicelistmodel.h',
  'sitsnapshot.h',
  'sitsorter.h',
  'sitsortlistmodel.h',
  'sitspinbutton.h',
  'sitspinner.h',
  'sitstack.h',
  'sitstacksidebar.h',
  'sitstackswitcher.h',
  'sitstringfilter.h',
  'sitstringlist.h',
  'sitstringsorter.h',
  'sitstyleprovider.h',
  'sitsvg.h',
  'sitswitch.h',
  'sitsymbolicpaintable.h',
  'sittestatcontext.h',
  'sittestutils.h',
  'sittext.h',
  'sittextbuffer.h',
  'sittextchild.h',
  'sittextiter.h',
  'sittextmark.h',
  'sittexttag.h',
  'sittexttagtable.h',
  'sittextview.h',
  'sittogglebutton.h',
  'sittooltip.h',
  'sittreeexpander.h',
  'sittreelistmodel.h',
  'sittreelistrowsorter.h',
  'sittypes.h',
  'siturilauncher.h',
  'sitvideo.h',
  'sitviewport.h',
  'sitwidget.h',
  'sitwidgetpaintable.h',
  'sitwindow.h',
  'sitwindowcontrols.h',
  'sitwindowgroup.h',
  'sitwindowhandle.h',
  'sit.h',
])

install_headers(sit_public_headers, subdir: 'sit-1/sit/')
install_headers(sit_deprecated_headers, subdir: 'sit-1/sit/deprecated')
install_headers(sit_print_headers, subdir: 'sit-1/sit/print')

sitx_public_headers = files('sitextras.h')
sitx_gtk_sources = files('sitwidgetextras.c', 'sitglass.c', 'sitasync.c', 'sitio.c', 'sitring.c', 'sitotp.c')
install_headers(sitx_public_headers, subdir: 'sit-1/sit/')

sit_sources = sit_public_sources + sit_private_sources + sitx_gtk_sources

if os_unix and tracker3_dep.found()
  sit_sources += 'sitsearchenginetracker3.c'
endif

sit_unix_print_main_header = [
  'situnixprint.h'
]

if os_unix
  install_headers(sit_unix_print_main_header, subdir: 'sit-1/unix-print/sit')
  install_headers(sit_unix_print_headers, subdir: 'sit-1/unix-print/sit/print')
  sit_sources += sit_unix_print_sources
endif

if os_win32
  sit_sources += sit_win32_print_sources
  sit_sources += [
    'sitapplication-win32.c',
    'sitcolorpickerwin32.c',
    'sitimcontextime.c',
    'sitfilechoosernativewin32.c',
    'sitwin32.c',
    'sitshowwin32.c',
  ]
endif

if x11_enabled
  sit_sources += ['sitapplication-x11.c', 'sitmountoperation-x11.c']
endif

if wayland_enabled
  xml = wlmod.find_protocol('text-input', state: 'unstable', version: 3)
  sit_sources += [
    wlmod.scan_xml(xml),
    'sitimcontextwayland.c',
    'sitapplication-wayland.c',
  ]
endif

if x11_enabled or wayland_enabled
  sit_sources += ['sitapplication-dbus.c']
endif

if win32_enabled
  sit_sources += ['sitmountoperation-stub.c']
endif

if macos_enabled
  sit_sources += files([
    'sitsearchenginequartz.c',
    'sitapplication-quartz.c',
    'sitapplication-quartz-menu.c',
    'sitcolorpickerquartz.c',
    'sitfilechoosernativequartz.c',
    'sitimcontextquartz.c',
    'sitquartz.c',
    'sitwindowbuttonsquartz.c',
  ])

  sit_cargs += ['-xobjective-c']  # FIXME? maybe add_languages() instead?
endif

if android_enabled
  sit_sources += files([
    'sitapplication-android.c',
    'sitfilechoosernativeandroid.c',
    'sitimcontextandroid.c',
  ])
endif

if not (x11_enabled or win32_enabled)
  sit_sources += ['sitmountoperation-stub.c', ]
endif

if not os_win32
  sit_sources += ['sitopenuriportal.c', ]
endif

gen_gtk_gresources_xml = find_program('gen-gtk-gresources-xml.py')
sit_gresources_xml = configure_file(output: 'gtk.gresources.xml',
  command: [
    gen_gtk_gresources_xml,
    meson.current_source_dir(),
    host_machine.endian(),
    '@OUTPUT@'
  ],
)

theme_deps = []
# For git checkouts, but not for tarballs...
if not fs.exists('theme/Default/Default-light.css')
  # ... build the theme files
  sassc = find_program('sassc', native: true)
  sassc_opts = [ '-a', '-M', '-t', 'compact' ]

  subdir('theme/Default')

  theme_deps += [
    default_theme_deps,
  ]
endif

sitresources = gnome.compile_resources('sitresources',
  sit_gresources_xml,
  dependencies: theme_deps,
  source_dir: [
    # List in order of preference
    meson.current_build_dir(),
    meson.current_source_dir(),
  ],
  c_name: '_sit',
  extra_args: '--manual-register',
)

foreach lang : [
    'bn',
    'de',
    'da',
    'fr',
    'es',
    'et',
    'fi',
    'hi',
    'hu',
    'it',
    'ja',
    'ko',
    'lt',
    'ms',
    'nb',
    'nl',
    'pl',
    'pt',
    'ru',
    'sv',
    'th',
    'uk',
    'zh'
  ]
  conf = configuration_data()
  conf.set('lang', lang)
  resxml = configure_file(input: 'emoji/gresource.xml.in',
    output: lang + '.gresource.xml',
    configuration: conf
  )

  gnome.compile_resources(lang,
    resxml,
    source_dir: meson.current_source_dir() / 'emoji',
    gresource_bundle: true,
    install: true,
    install_dir: sit_datadir / 'sit-1/emoji',
  )
endforeach

sit_x11_sources = files([
  'sitapplication-x11.c',
  'sitmountoperation-x11.c',
])

sit_wayland_sources = files([
  'sitapplication-wayland.c'
])

sit_use_wayland_or_x11_c_sources = files([
  'sitapplication-dbus.c'
])

sit_dbus_src = gnome.gdbus_codegen('sitdbusgenerated',
  sources:'sitdbusinterfaces.xml',
  interface_prefix: 'org.Sit.',
  namespace: '_Sit',
)

sitmarshalers = gnome.genmarshal('sitmarshalers',
  sources: 'sitmarshalers.list',
  prefix: '_sit_marshal',
  valist_marshallers: true,
)

gtkmarshal_h = sitmarshalers[1]

sittypebuiltins = gnome.mkenums('sittypebuiltins',
  sources: sit_public_headers + sit_deprecated_headers + sit_print_headers,
  c_template: 'sittypebuiltins.c.template',
  h_template: 'sittypebuiltins.h.template',
  install_dir: sit_includedir / 'sit-1/sit',
  install_header: true,
)

gtktypebuiltins_h = sittypebuiltins[1]

sitprivatetypebuiltins = gnome.mkenums('sitprivatetypebuiltins',
  sources: sit_private_type_headers,
  c_template: 'sitprivatetypebuiltins.c.template',
  h_template: 'sitprivatetypebuiltins.h.template',
)

gtkprivatetypebuiltins_h = sitprivatetypebuiltins[1]

# Generate sittypefuncs.inc
typefuncs = custom_target('sittypefuncs.inc',
  depends: [ gdkenum_h, gskenum_h, ],
  output: 'sittypefuncs.inc',
  input: gdk_headers +
    gsk_public_headers +
    sit_public_headers +
    sit_deprecated_headers +
    [ gtktypebuiltins_h, ] +
    [ sit_css_enum_h, gdkenum_h, gskenum_h, ],
  command: [
    find_program('gentypefuncs.py'),
    '@OUTPUT@',
    '@INPUT@',
  ],
  install: false,
)

if os_win32
  xdp_dbus_generated = []
else
  xdp_dbus_generated = gnome.gdbus_codegen('xdp-dbus',
    sources : 'org.freedesktop.portal.OpenURI.xml',
    interface_prefix : 'org.freedesktop.portal.',
    namespace : 'SitXdp',
  )
endif

gtkconfig_cdata = configuration_data()
gtkconfig_cdata.set('SIT_ACCESSIBILITY_ATSPI', sit_a11y_backends.contains('atspi'))

sitconfig = configure_file(
  input: 'sitconfig.h.meson',
  output: 'sitconfig.h',
  configuration: gtkconfig_cdata,
  install_dir: sit_includedir / 'sit-1/sit',
)

gtkversion_cdata = configuration_data()
gtkversion_cdata.set('SIT_MAJOR_VERSION', sit_major_version)
gtkversion_cdata.set('SIT_MINOR_VERSION', sit_minor_version)
gtkversion_cdata.set('SIT_MICRO_VERSION', sit_micro_version)
gtkversion_cdata.set('SIT_BINARY_AGE', sit_binary_age)
gtkversion_cdata.set('SIT_INTERFACE_AGE', sit_interface_age)
gtkversion_cdata.set('SIT_VERSION', sit_version)
gtkversion_cdata.set('SIT_API_VERSION', sit_api_version)

if host_machine.system() == 'windows'
  v = sit_binary_version.split('.')
  sit_manifest_version = '.'.join(v.get(0, '0'), v.get(1, '0'), v.get(2, '0'), v.get(3, '0'))
  gtkversion_cdata.set('SIT_MANIFEST_VERSION', sit_manifest_version)
endif

sitversion = configure_file(input: 'sitversion.h.in',
  output: 'sitversion.h',
  configuration: gtkversion_cdata,
  install: true,
  install_dir: sit_includedir / 'sit-1/sit',
)

sit_gen_headers = [
  gtkmarshal_h,
  gtktypebuiltins_h,
  gtkprivatetypebuiltins_h,
  sitconfig,
  sitversion,
]

font_script_language_sources = files([
  'language-names.c',
])

sit_sources += [
  sit_a11y_src,
  sit_dbus_src,
  sit_deprecated_sources,
  inspector_sources,
  media_sources,
  sitresources,
  sitmarshalers,
  sitprivatetypebuiltins,
  sittypebuiltins,
  font_script_language_sources,
]

sit_deps = [
  gmodule_dep,
  gobject_dep,
  platform_gio_dep,
  pangocairo_dep,
  harfbuzz_dep,
  hb_subset_dep,
  fribidi_dep,
  cairogobj_dep,
  fontconfig_dep,
  pixbuf_dep,
  epoxy_dep,
  media_deps,
  libm,
  graphene_dep,
  accesskit_dep,
  profile_conf_h,
]

if x11_enabled
  x11_data_prefix = dependency('x11').get_variable(pkgconfig: 'prefix')

  sit_cargs += [ '-DX11_DATA_PREFIX="@0@"'.format(x11_data_prefix), ]
  sit_sources += sit_x11_sources
  sit_deps += [ xi_dep, x11_dep, ]
endif

if wayland_enabled
  sit_sources += sit_wayland_sources
endif

if broadway_enabled
  sit_sources += ['sitimcontextbroadway.c']
endif

if win32_enabled
  sit_cargs += ['-DSIT_PRINT_BACKENDS="file,lpr"']
  sit_deps += [ giowin32_dep, pangowin32_dep ]

  sit_deps += [
    cc.find_library('advapi32'),
    cc.find_library('comctl32'),
    cc.find_library('crypt32'), # For CryptProtectMemory()
    cc.find_library('dwmapi'),
    cc.find_library('imm32'),
    cc.find_library('setupapi'),
    cc.find_library('winmm'),
  ]

  gtkwin32rc = configure_file(input: 'gtk-win32.rc.body.in',
    output: 'gtk-win32.rc.body',
    configuration: gtkversion_cdata,
  )

  win32_manifest = configure_file(input: 'libgtk.manifest.in',
    output: 'libgtk.manifest',
    configuration: gtkversion_cdata,
  )

  win32res = import('windows').compile_resources(gtkwin32rc, include_directories: win32rcinc)
  sit_sources += win32res
endif

# So we don't add these twice
if x11_enabled or wayland_enabled
  sit_sources += sit_use_wayland_or_x11_c_sources
endif

if pangoft_dep.found()
  sit_deps += pangoft_dep
endif

if macos_enabled
  sit_macos_frameworks = [
    'AppKit',
  ]
  sit_deps += [dependency('appleframeworks', modules: sit_macos_frameworks)]
endif

sit_deps += cloudproviders_dep

if os_unix
  sit_deps += tracker3_dep
endif

if iride_dep.found()
  sit_deps += iride_dep
endif

# Unconditional. If libintl isn't found,
# the object just does nothing being in the deplist
sit_deps += libintl_dep

if os_linux
  install_data('gtk-mime.xml', install_dir: join_paths (sit_datadir, 'mime/packages'), install_tag: 'runtime')
endif

sit_settings_schemas = [
  'org.sinty.sit.Settings.FileChooser.gschema.xml',
  'org.sinty.sit.Settings.ColorChooser.gschema.xml',
  'org.sinty.sit.Settings.EmojiChooser.gschema.xml',
  'org.sinty.sit.Settings.Debug.gschema.xml',
  'org.sinty.sit.Inspector.gschema.xml',
]

install_data(sit_settings_schemas, install_dir: sit_schemasdir, install_tag: 'runtime')
gnome.compile_schemas(depend_files: files(sit_settings_schemas), build_by_default: true)
sit_schema_build_dir = meson.current_build_dir()

# Check for more things
if cc.has_header('langinfo.h')
  foreach nl_enum: [ '_NL_MEASUREMENT_MEASUREMENT',
                     '_NL_PAPER_HEIGHT',
                     '_NL_PAPER_WIDTH',
                     '_NL_TIME_FIRST_WEEKDAY', ]
    cdata.set('HAVE_' + nl_enum, cc.has_header_symbol('langinfo.h', nl_enum))
  endforeach
endif

# Generate versions for macOS dylib
darwin_versions = [
  # compatibility version
  1 + '@0@'.format(sit_binary_age - sit_interface_age).to_int(),
  # current version
  '@0@.@1@'.format(1 + '@0@'.format(sit_binary_age - sit_interface_age).to_int(), sit_interface_age),
]

foundationc = find_program('foundationc-selfhost', 'foundationc')
foundation_native = custom_target('sit-foundation',
  output: ['sit_foundation.o', 'sit_layout.h', 'sit_input.h'],
  depend_files: files(
    '../foundation/layout/foundation.package',
    '../foundation/layout/foundation.lock',
    '../foundation/layout/src/distribute.fn',
    '../foundation/layout/src/box.fn',
    '../foundation/layout/src/center.fn',
    '../foundation/layout/src/overlay.fn',
    '../foundation/layout/src/grid.fn',
    '../foundation/input/foundation.package',
    '../foundation/input/foundation.lock',
    '../foundation/input/src/kinetic.fn',
    '../foundation/input/src/swipe.fn',
  ),
  command: [
    find_program('../build-aux/meson/build-foundation.py'),
    '--compiler', foundationc,
    '--package', meson.project_source_root() / 'foundation' / 'layout',
    '--header', '@OUTPUT1@',
    '--package', meson.project_source_root() / 'foundation' / 'input',
    '--header', '@OUTPUT2@',
    '--work', meson.current_build_dir() / 'foundation',
    '--object', '@OUTPUT0@',
    '--ar', find_program('ar'),
    '--', cc.cmd_array(), get_option('c_args'), '-fPIC',
  ],
)

# Library
libgtk_static = static_library('sit',
  sources: [typefuncs, sit_sources, gtkmarshal_h, gtkprivatetypebuiltins_h, xdp_dbus_generated, foundation_native[1], foundation_native[2]],
  c_args: sit_cargs + print_backend_cflags + common_cflags,
  include_directories: [confinc, gdkinc, gskinc, gtkinc],
  dependencies: sit_deps + [libgtk_css_dep, libgdk_dep, libgsk_dep, media_deps, print_backend_deps],
  link_with: [libgtk_css, libgdk, libgsk ],
  objects: foundation_native[0],
)

libgtk = shared_library('sit-1',
  c_args: sit_cargs + common_cflags,
  include_directories: [confinc, gdkinc, gskinc, gtkinc],
  dependencies: sit_deps + [libgtk_css_dep, libgdk_dep, libgsk_dep],
  link_whole: [libgtk_static, libgtk_css, libgdk, libgsk ],
  link_args: common_ldflags,
  soversion: sit_soversion,
  version: sit_library_version,
  darwin_versions: darwin_versions,
  gnu_symbol_visibility: 'hidden',
  install: true,
)

sit_dep_sources = [sitconfig, sitversion, gtktypebuiltins_h]

# Introspection
if build_gir
  gir_args = [
    '-DSIT_COMPILATION',
    '--quiet',
     '--doc-format=gi-docgen',
  ]

  gdk_gir_inc = [ 'cairo-1.0', 'Gio-2.0', 'GdkPixbuf-2.0', 'Pango-1.0', 'PangoCairo-1.0' ]

  gdk_gir = gnome.generate_gir(libgtk,
    sources: gdk_public_headers + gdk_deprecated_headers + gdk_public_sources + gdk_deprecated_sources + [ gdkenum_h ],
    namespace: 'Gdk',
    nsversion: sit_api_version,
    identifier_prefix: 'Gdk',
    symbol_prefix: 'gdk',
    export_packages: 'sit-1',
    includes: gdk_gir_inc,
    header: 'gdk/gdk.h',
    install: true,
    dependencies: libgdk_dep,
    extra_args: gir_args,
    fatal_warnings: false,
  )
  sit_dep_sources += gdk_gir

  if x11_enabled
    gdk_x11_gir = gnome.generate_gir(libgtk,
      sources: gdk_x11_public_headers + gdk_x11_public_sources,
      namespace: 'GdkX11',
      nsversion: sit_api_version,
      identifier_prefix: 'Gdk',
      symbol_prefix: 'gdk',
      export_packages: 'sit-1-x11',
      includes: [ gdk_gir[0], 'xlib-2.0', ],
      install: true,
      dependencies: libgdk_dep,
      header: 'gdk/x11/gdkx.h',
      extra_args: gir_args,
      fatal_warnings: get_option('werror'),
    )
    sit_dep_sources += gdk_x11_gir
  endif

  if wayland_enabled
    gdk_wayland_gir = gnome.generate_gir(libgtk,
      sources: gdk_wayland_public_headers + gdk_wayland_sources,
      namespace: 'GdkWayland',
      nsversion: sit_api_version,
      identifier_prefix: 'Gdk',
      symbol_prefix: 'gdk',
      export_packages: 'sit-1-wayland',
      includes: [ gdk_gir[0], ],
      install: true,
      dependencies: libgdk_dep,
      header: 'gdk/wayland/gdkwayland.h',
      extra_args: gir_args,
      fatal_warnings: get_option('werror'),
    )
    sit_dep_sources += gdk_wayland_gir
  endif

  if win32_enabled
    gdk_win32_gir = gnome.generate_gir(libgtk,
      sources: gdk_win32_public_headers + gdk_win32_public_sources,
      namespace: 'GdkWin32',
      nsversion: sit_api_version,
      identifier_prefix: 'Gdk',
      symbol_prefix: 'gdk',
      export_packages: 'gtk4-win32',
      includes: [ gdk_gir[0], 'win32-1.0', ],
      install: true,
      dependencies: libgdk_dep,
      header: 'gdk/win32/gdkwin32.h',
      extra_args: gir_args,
      # https://gitlab.gnome.org/GNOME/gobject-introspection/-/issues/574
      fatal_warnings: false,
    )
    sit_dep_sources += gdk_win32_gir
  endif

  if macos_enabled
    gdk_macos_gir = gnome.generate_gir(libgtk,
      sources: gdk_macos_public_headers + gdk_macos_public_sources,
      namespace: 'GdkMacos',
      nsversion: sit_api_version,
      identifier_prefix: 'Gdk',
      symbol_prefix: 'gdk',
      export_packages: 'gtk4-macos',
      includes: [ gdk_gir[0], ],
      install: true,
      dependencies: libgdk_dep,
      header: 'gdk/macos/gdkmacos.h',
      extra_args: gir_args,
      fatal_warnings: get_option('werror'),
    )
    sit_dep_sources += gdk_macos_gir
  endif

  if android_enabled
    gdk_android_gir = gnome.generate_gir(libgtk,
      sources: gdk_android_public_headers + gdk_android_sources,
      namespace: 'GdkAndroid',
      nsversion: sit_api_version,
      identifier_prefix: 'Gdk',
      symbol_prefix: 'gdk',
      export_packages: 'gtk4-android',
      includes: [ gdk_gir[0], ],
      install: true,
      dependencies: libgdk_dep,
      header: 'gdk/android/gdkandroid.h',
      extra_args: gir_args,
      fatal_warnings: get_option('werror'),
    )
    sit_dep_sources += gdk_android_gir
  endif

  gsk_gir_inc = [ gdk_gir[0], 'Graphene-1.0' ]

  gsk_gir = gnome.generate_gir(libgtk,
    sources: gsk_public_headers + gsk_public_sources + [ gskenum_h ],
    namespace: 'Gsk',
    nsversion: sit_api_version,
    identifier_prefix: 'Gsk',
    symbol_prefix: 'gsk',
    export_packages: 'sit-1',
    includes: gsk_gir_inc,
    header: 'gsk/gsk.h',
    install: true,
    dependencies: libgsk_dep,
    extra_args: gir_args,
    fatal_warnings: false,
  )
  sit_dep_sources += gsk_gir

  sit_introspection_sources = [
    sit_public_headers,
    sit_public_sources,
    sit_print_headers,
    sit_css_public_headers,
    sit_css_public_sources,
    sit_deprecated_headers,
    sit_deprecated_sources,
    gtktypebuiltins_h,
    sitversion,
    sitconfig,
  ]

  if os_unix
    sit_introspection_sources += [ sit_unix_print_headers + sit_unix_print_main_header, sit_unix_print_sources ]
  endif

  if os_win32
    sit_introspection_sources += [ sit_win32_print_headers, sit_win32_print_sources ]
  endif

  sitx_sources = sitx_public_headers + sitx_gtk_sources
  if wayland_enabled
    sitx_sources += sit_wayland_public_headers + sitx_wayland_sources
  endif

  sit_gir = gnome.generate_gir(libgtk,
    sources: sit_introspection_sources + sitx_sources,
    namespace: 'Sit',
    nsversion: '1',
    identifier_prefix: 'Sit',
    symbol_prefix: 'sit',
    export_packages: 'sit-1',
    includes: [ gdk_gir[0], gsk_gir[0], ],
    header: 'sit/sit.h',
    install: true,
    dependencies: [sit_deps, libgsk_dep],
    extra_args: gir_args,
    fatal_warnings: false,
  )
  sit_dep_sources += sit_gir
endif

libgtk_dep = declare_dependency(sources: sit_dep_sources,
  include_directories: [confinc, gtkinc],
  dependencies: sit_deps + [libgtk_css_dep, libgdk_dep, libgsk_dep],
  link_with: libgtk,
  link_args: common_ldflags,
)

libgtk_static_dep = declare_dependency(sources: sit_dep_sources,
  include_directories: [confinc, gtkinc],
  dependencies: sit_deps + [libgtk_css_dep, libgdk_dep, libgsk_dep],
  link_with: [libgtk_static, libgtk_css, libgdk, libgsk ],
  link_args: common_ldflags,
)

subdir('compose')
