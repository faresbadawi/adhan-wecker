// Uhr auswählen: alle Bilal-Uhren im selben WLAN (die Uhr sucht per mDNS, /api/peers).
// Tippen öffnet die Oberfläche der anderen Uhr; in der Android-App merkt sich die App die neue Uhr.
import { useEffect, useState } from 'react';
import { IonPage, IonContent, IonList, IonItem, IonLabel, IonNote, IonIcon, IonButton, IonSpinner } from '@ionic/react';
import { checkmarkCircle, timeOutline, refreshOutline, chevronForward, chevronBack } from 'ionicons/icons';
import { Bar } from '../components/Header.jsx';
import Section from '../components/Section.jsx';
import { t, lang } from '../lib/i18n.js';
import { api } from '../lib/store.js';
import { native } from '../lib/native.js';

export function openClock(ip) {
  const url = 'http://' + ip + '/';
  const n = native();
  if (n && n.useClock) n.useClock(url); // Android: neue Uhr merken und laden
  else location.href = url;
}

export default function Clocks() {
  const [list, setList] = useState(null);
  const load = fresh => {
    setList(null);
    api('/api/peers' + (fresh ? '?fresh=1' : '')).then(r => setList(r.ok && Array.isArray(r.data) ? r.data : [])).catch(() => setList([]));
  };
  useEffect(() => { load(false); }, []);
  const chev = lang() === 'ar' ? chevronBack : chevronForward;
  return (
    <IonPage>
      <Bar title={t('clocks_title')} back="/settings" gear={false} />
      <IonContent>
        <Section hint={t('clocks_hint')}>
          {list === null && <div className="center pad"><IonSpinner /></div>}
          {list && (
            <IonList inset>
              {list.map(c => (
                <IonItem key={c.ip} button={!c.self} detail={!c.self} detailIcon={chev} onClick={c.self ? undefined : () => openClock(c.ip)}>
                  <IonIcon slot="start" icon={c.self ? checkmarkCircle : timeOutline} className={c.self ? 'accent' : ''} />
                  <IonLabel>
                    {c.name}
                    <p>{t('model_' + c.model) !== 'model_' + c.model ? t('model_' + c.model) : c.model} · <span className="ltr">{c.ip}</span></p>
                  </IonLabel>
                  {c.self && <IonNote slot="end">{t('clocks_this')}</IonNote>}
                </IonItem>
              ))}
            </IonList>
          )}
          {list && list.length < 2 && <p className="section-hint">{t('clocks_none')}</p>}
        </Section>
        <div className="pad-x">
          <IonButton expand="block" shape="round" fill="outline" disabled={list === null} onClick={() => load(true)}>
            <IonIcon slot="start" icon={refreshOutline} />{t('clocks_search')}
          </IonButton>
        </div>
      </IonContent>
    </IonPage>
  );
}
