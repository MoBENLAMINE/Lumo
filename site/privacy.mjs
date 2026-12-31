// The privacy policy, checked against src/ and android/ (every network request the apps make).
const dl = rows => `<dl>${rows.map(([t, d]) => `<dt>${t}</dt><dd>${d}</dd>`).join('')}</dl>`, ul = r => `<ul>${r.map(x => `<li>${x}</li>`).join('')}</ul>`;
const issues = '<a href="https://github.com/MoBENLAMINE/Nilo/issues" dir="ltr">github.com/MoBENLAMINE/Nilo/issues</a>';
export const P = {
  fr: {
    title: 'Politique de confidentialité', date: 'En vigueur depuis le 31 décembre 2026', desc: 'Ce que Nilo garde sur votre ordinateur, ce qui part sur Internet et vers qui, et comment le désactiver.',
    body: `<p>Cette politique concerne Nilo pour Windows et Linux, son application Android, son application pour montre Wear OS et ce site. Nilo est publié par mo_benlamine (Mohammed BENLAMINE).</p>
<h2>L’essentiel</h2>
<p>Nilo n’a pas de compte, pas de publicité et pas de télémétrie. L’éditeur n’exploite aucun serveur : il ne reçoit, ne vend et ne partage aucune donnée sur vous. Nilo travaille sur votre ordinateur et contacte seulement les services listés plus bas, pour les fonctions que vous utilisez.</p>
<h2>Ce qui reste sur votre ordinateur</h2>
${ul(['Vos réglages, vos thèmes, vos notes et vos statistiques d’utilisation.', 'L’état de vos sessions Claude Code : demandes, réponses, fichiers modifiés, étapes. Pour le recevoir, Nilo ajoute, avec votre accord, un lien dans les réglages de Claude Code.', 'Votre voix. Elle est transformée en texte sur votre ordinateur, l’audio n’est envoyé à personne. Le texte de vos dictées et vos notes vocales est gardé dans un fichier local, que vous pouvez vider.', 'Vos conversations avec Claude dans Nilo, sauf si vous désactivez leur conservation.', 'L’historique du presse-papiers, désactivé au départ. Il reste en mémoire et disparaît à la fermeture de Nilo.'])}
<h2>Ce qui part sur Internet</h2>
<p>Comme pour toute connexion, chaque service contacté voit l’adresse IP de votre connexion. Chacun applique sa propre politique de confidentialité.</p>
${dl([
['Anthropic (Claude)', 'Si vous êtes connecté à Claude Code, Nilo utilise la connexion déjà enregistrée sur votre ordinateur pour demander à api.anthropic.com l’usage de votre forfait et la liste de vos sessions cloud. Cette liste se désactive dans Réglages, Claude Code. Quand vous écrivez à Claude depuis Nilo, l’interrogez sur un texte sélectionné ou activez la mise au propre de vos dictées par Claude, ce texte est envoyé à Anthropic par Claude Code, avec votre compte. Il en va de même pour Notion si vous l’avez relié à votre compte Claude.'],
['Météo : Open-Meteo', 'Seulement si vous indiquez une ville : son nom, puis ses coordonnées. Nilo ne lit pas votre position GPS.'],
['Adresse IP publique : ipify', 'Quand la page Système est ouverte, Nilo demande votre adresse publique à api.ipify.org pour vous l’afficher, au plus une fois toutes les 10 minutes. Cela se désactive dans les réglages.'],
['Paroles : LRCLIB', 'Dans le lecteur plein écran, le titre, l’artiste et la durée du morceau sont envoyés à lrclib.net pour trouver les paroles. Cela se désactive dans les réglages.'],
['Pochettes', 'Si votre lecteur de musique donne une adresse Internet pour la pochette, Nilo la télécharge à cette adresse.'],
['Calendrier : Nager.Date et vos liens', 'Quand le calendrier est affiché, l’année et votre pays (celui du système ou celui que vous choisissez) sont envoyés à date.nager.at pour les jours fériés. Les calendriers que vous ajoutez par un lien iCal sont lus directement à cette adresse.'],
['GitHub', 'Nilo cherche une nouvelle version une fois par jour, ce qui se désactive dans Réglages, Mises à jour. Le moteur de dictée est téléchargé depuis GitHub quand vous le demandez. Si l’outil gh de GitHub est installé, il sert à afficher vos pull requests, avec votre compte.'],
['Vos propres machines', 'Si vous suivez des sessions sur un serveur, Nilo passe par votre connexion SSH. Avec Ollama, le chat reste sur votre ordinateur.'],
['E-mail', '« Envoyer à Instinct » ouvre un brouillon dans votre messagerie. Rien ne part sans que vous l’envoyiez.'],
])}
<h2>Téléphone et montre</h2>
${ul(['La liaison avec le téléphone est désactivée au départ. Une fois activée, le téléphone parle directement à votre ordinateur, sur votre réseau local ou votre réseau Tailscale. Les échanges sont chiffrés et réservés aux téléphones que vous avez reliés.', 'L’appareil photo sert seulement à lire le code QR.', 'Entre le téléphone et la montre, les données passent par le service Wear OS de Google.', 'Si vous dictez depuis le téléphone ou la montre, c’est le service vocal de l’appareil, souvent celui de Google, qui écoute et transcrit.', 'Notifications : Nilo affiche une notification sur votre téléphone quand un agent a besoin de vous. Rien d’autre n’est envoyé.', 'Le déverrouillage par empreinte ou par visage se fait sur votre téléphone. Nilo ne reçoit ni ne conserve ces données.'])}
<h2>Ce site</h2>
<p>Ce site ne pose pas de cookie et n’utilise aucun outil de mesure. Il est hébergé par GitHub Pages, et GitHub peut enregistrer l’adresse IP des visiteurs pour des raisons de sécurité.</p>
<h2>Effacer vos données</h2>
<p>Vos données étant sur vos appareils, vous les consultez et les effacez vous-même. Sur Windows, les réglages sont dans la clé de registre <span dir="ltr">HKEY_CURRENT_USER\\Software\\lumo</span> et les fichiers dans les dossiers <span dir="ltr">lumo</span> de <span dir="ltr">%LOCALAPPDATA%</span> et <span dir="ltr">%APPDATA%</span>. Sur Android, effacez les données de l’application ou désinstallez-la. Pour les données envoyées aux services ci-dessus, adressez-vous à eux.</p>
<h2>Enfants</h2><p>Nilo est un outil pour développeurs. Il ne s’adresse pas aux enfants et l’éditeur ne recueille aucune donnée les concernant.</p>
<h2>Changements et contact</h2>
<p>Si Nilo change sa façon de traiter les données, cette page et sa date sont mises à jour. Pour toute question : ${issues}. Ces messages sont publics, n’y écrivez rien de confidentiel.</p>` },
  en: {
    title: 'Privacy policy', date: 'In effect since 31 December 2026', desc: 'What Nilo keeps on your computer, what goes to the Internet and to whom, and how to turn it off.',
    body: `<p>This policy covers Nilo for Windows and Linux, its Android app, its Wear OS watch app and this website. Nilo is published by mo_benlamine (Mohammed BENLAMINE).</p>
<h2>In short</h2>
<p>Nilo has no account, no advertising and no telemetry. The publisher runs no server, and does not receive, sell or share any data about you. Nilo works on your computer and only contacts the services listed below, for the features you use.</p>
<h2>What stays on your computer</h2>
${ul(['Your settings, themes, notes and usage statistics.', 'The state of your Claude Code sessions: requests, answers, changed files, steps. To receive it, Nilo adds a hook to Claude Code’s settings, with your agreement.', 'Your voice. It is turned into text on your computer, and the audio is sent to no one. The text of your dictations and voice notes is kept in a local file that you can clear.', 'Your conversations with Claude in Nilo, unless you turn off keeping them.', 'The clipboard history, off at first. It stays in memory and disappears when Nilo closes.'])}
<h2>What goes to the Internet</h2>
<p>As with any connection, each service contacted sees the IP address of your connection. Each one applies its own privacy policy.</p>
${dl([
['Anthropic (Claude)', 'If you are signed in to Claude Code, Nilo uses the sign-in already saved on your computer to ask api.anthropic.com for your plan usage and the list of your cloud sessions. You can turn that list off in Settings, Claude Code. When you write to Claude from Nilo, ask about selected text or turn on the clean-up of your dictations by Claude, that text is sent to Anthropic by Claude Code, with your account. The same goes for Notion if you connected it to your Claude account.'],
['Weather: Open-Meteo', 'Only if you enter a city: its name, then its coordinates. Nilo does not read your GPS position.'],
['Public IP address: ipify', 'While the System page is open, Nilo asks api.ipify.org for your public address to show it to you, at most once every 10 minutes. You can turn this off in the settings.'],
['Lyrics: LRCLIB', 'In the fullscreen player, the title, artist and length of the song are sent to lrclib.net to find its lyrics. You can turn this off in the settings.'],
['Album covers', 'If your music player gives an Internet address for the cover, Nilo downloads it from that address.'],
['Calendar: Nager.Date and your links', 'While the calendar is showing, the year and your country (from the system, or the one you choose) are sent to date.nager.at for public holidays. Calendars you add with an iCal link are read directly from that address.'],
['GitHub', 'Nilo looks for a new version once a day, which you can turn off in Settings, Updates. The dictation engine is downloaded from GitHub when you ask for it. If GitHub’s gh tool is installed, it is used to show your pull requests, with your account.'],
['Your own machines', 'If you follow sessions on a server, Nilo goes through your own SSH connection. With Ollama, the chat stays on your computer.'],
['Email', '“Send to Instinct” opens a draft in your mail app. Nothing leaves unless you send it.'],
])}
<h2>Phone and watch</h2>
${ul(['The link with the phone is off at first. Once on, the phone talks directly to your computer, over your local network or your Tailscale network. The exchange is encrypted and limited to the phones you have paired.', 'The camera is only used to read the QR code.', 'Between the phone and the watch, data goes through Google’s Wear OS service.', 'If you dictate from the phone or the watch, the device’s own voice service, often Google’s, listens and transcribes.', 'Notifications: Nilo shows a notification on your phone when an agent needs you. Nothing else is sent.', 'Unlocking with a fingerprint or face happens on your phone. Nilo never receives or stores these data.'])}
<h2>This website</h2>
<p>This website sets no cookies and uses no analytics. It is hosted by GitHub Pages, and GitHub may log visitors’ IP addresses for security.</p>
<h2>Deleting your data</h2>
<p>Your data is on your devices, so you can view and delete it yourself. On Windows, settings are in the registry key <span dir="ltr">HKEY_CURRENT_USER\\Software\\lumo</span> and files are in the <span dir="ltr">lumo</span> folders of <span dir="ltr">%LOCALAPPDATA%</span> and <span dir="ltr">%APPDATA%</span>. On Android, clear the app’s data or uninstall it. For data sent to the services above, contact those services.</p>
<h2>Children</h2><p>Nilo is a tool for developers. It is not aimed at children, and the publisher collects no data about them.</p>
<h2>Changes and contact</h2>
<p>If Nilo changes how it handles data, this page and its date are updated. For any question: ${issues}. Those messages are public, so do not write anything confidential there.</p>` },
  ar: {
    title: 'سياسة الخصوصية', date: 'سارية منذ 31 ديسمبر 2026', desc: 'ما يحتفظ به Nilo على حاسوبك، وما يُرسل إلى الإنترنت وإلى من، وكيف توقفه.',
    body: `<p>تخص هذه السياسة تطبيق Nilo على Windows وLinux، وتطبيقه على Android، وتطبيقه لساعات Wear OS، وهذا الموقع. ينشر Nilo الناشر mo_benlamine (Mohammed BENLAMINE).</p>
<h2>باختصار</h2>
<p>لا يحتاج Nilo إلى حساب، ولا يعرض إعلانات، ولا يجمع بيانات استخدام. لا يشغّل الناشر أي خادم، ولا يتلقى أي بيانات عنك ولا يبيعها ولا يشاركها. يعمل Nilo على حاسوبك ولا يتصل إلا بالخدمات المذكورة أدناه، من أجل الميزات التي تستخدمها.</p>
<h2>ما يبقى على حاسوبك</h2>
${ul(['إعداداتك ومظاهرك وملاحظاتك وإحصاءات استخدامك.', 'حالة جلسات Claude Code: الطلبات والإجابات والملفات المعدّلة والخطوات. ولكي يتلقاها، يضيف Nilo بموافقتك رابطًا في إعدادات Claude Code.', 'صوتك. يُحوَّل إلى نص على حاسوبك ولا يُرسل التسجيل إلى أحد. يُحفظ نص ما تمليه وملاحظاتك الصوتية في ملف محلي يمكنك إفراغه.', 'محادثاتك مع Claude داخل Nilo، إلا إذا أوقفت حفظها.', 'سجل الحافظة، وهو متوقف في البداية. يبقى في الذاكرة ويختفي عند إغلاق Nilo.'])}
<h2>ما يُرسل إلى الإنترنت</h2>
<p>كما في أي اتصال، ترى كل خدمة عنوان IP الخاص باتصالك، وتطبّق كل منها سياسة الخصوصية الخاصة بها.</p>
${dl([
['Anthropic (Claude)', 'إذا كنت مسجّل الدخول في Claude Code، يستخدم Nilo تسجيل الدخول المحفوظ على حاسوبك ليطلب من api.anthropic.com مقدار استخدام اشتراكك وقائمة جلساتك السحابية. يمكنك إيقاف هذه القائمة من الإعدادات ثم Claude Code. وعندما تكتب إلى Claude من Nilo، أو تسأله عن نص محدد، أو تفعّل تنقيح ما تمليه بواسطة Claude، يُرسل ذلك النص إلى Anthropic عبر Claude Code وبحسابك. وينطبق الأمر نفسه على Notion إذا ربطته بحسابك في Claude.'],
['الطقس: Open-Meteo', 'فقط إذا أدخلت مدينة: يُرسل اسمها ثم إحداثياتها. لا يقرأ Nilo موقعك عبر GPS.'],
['عنوان IP العام: ipify', 'عندما تكون صفحة النظام مفتوحة، يطلب Nilo عنوانك العام من api.ipify.org ليعرضه لك، مرة كل 10 دقائق على الأكثر. يمكنك إيقاف ذلك من الإعدادات.'],
['كلمات الأغاني: LRCLIB', 'في المشغّل بملء الشاشة، يُرسل عنوان الأغنية والفنان والمدة إلى lrclib.net للعثور على الكلمات. يمكنك إيقاف ذلك من الإعدادات.'],
['أغلفة الألبومات', 'إذا أعطى مشغّل الموسيقى عنوانًا على الإنترنت للغلاف، ينزّله Nilo من ذلك العنوان.'],
['التقويم: Nager.Date وروابطك', 'أثناء عرض التقويم، تُرسل السنة وبلدك (من النظام أو الذي تختاره) إلى date.nager.at لمعرفة العطل. أما التقاويم التي تضيفها برابط iCal فتُقرأ مباشرة من ذلك العنوان.'],
['GitHub', 'يبحث Nilo عن إصدار جديد مرة في اليوم، ويمكنك إيقاف ذلك من الإعدادات ثم التحديثات. يُنزَّل محرك الإملاء من GitHub عندما تطلب ذلك. وإذا كانت أداة gh من GitHub مثبّتة، فهي تُستخدم لعرض طلبات الدمج الخاصة بك بحسابك.'],
['أجهزتك الخاصة', 'إذا تابعت جلسات على خادم، يمر Nilo عبر اتصال SSH الخاص بك. ومع Ollama تبقى المحادثة على حاسوبك.'],
['البريد الإلكتروني', 'يفتح «إرسال إلى Instinct» مسودة في تطبيق بريدك. لا يُرسل شيء ما لم ترسله بنفسك.'],
])}
<h2>الهاتف والساعة</h2>
${ul(['الاتصال بالهاتف متوقف في البداية. عند تفعيله، يتصل الهاتف مباشرة بحاسوبك عبر شبكتك المحلية أو شبكة Tailscale الخاصة بك. التبادل مشفّر ومقصور على الهواتف التي ربطتها.', 'تُستخدم الكاميرا لقراءة رمز QR فقط.', 'بين الهاتف والساعة، تمر البيانات عبر خدمة Wear OS من Google.', 'إذا أمليت من الهاتف أو الساعة، فإن خدمة الصوت في الجهاز، وهي غالبًا خدمة Google، هي التي تستمع وتكتب.', 'الإشعارات: يعرض نيلو إشعارًا على هاتفك عندما يحتاجك أحد الوكلاء. لا يُرسل أي شيء آخر.', 'يتم فتح القفل ببصمة الإصبع أو الوجه على هاتفك. لا يتلقى نيلو هذه البيانات ولا يخزّنها أبدًا.'])}
<h2>هذا الموقع</h2>
<p>لا يضع هذا الموقع ملفات تعريف ارتباط ولا يستخدم أدوات قياس. تستضيفه GitHub Pages، وقد تسجّل GitHub عناوين IP للزوار لأسباب أمنية.</p>
<h2>حذف بياناتك</h2>
<p>بياناتك على أجهزتك، فيمكنك الاطلاع عليها وحذفها بنفسك. على Windows، توجد الإعدادات في مفتاح السجل <span dir="ltr">HKEY_CURRENT_USER\\Software\\lumo</span> والملفات في مجلدات <span dir="ltr">lumo</span> داخل <span dir="ltr">%LOCALAPPDATA%</span> و<span dir="ltr">%APPDATA%</span>. وعلى Android، امسح بيانات التطبيق أو أزل تثبيته. أما البيانات المرسلة إلى الخدمات أعلاه، فتواصل مع تلك الخدمات.</p>
<h2>الأطفال</h2><p>Nilo أداة للمطوّرين. وهو غير موجّه للأطفال، ولا يجمع الناشر أي بيانات عنهم.</p>
<h2>التغييرات والتواصل</h2>
<p>إذا تغيّرت طريقة تعامل Nilo مع البيانات، تُحدَّث هذه الصفحة وتاريخها. لأي سؤال: ${issues}. هذه الرسائل علنية، فلا تكتب فيها شيئًا سريًا.</p>` },
};
