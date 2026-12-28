# Publish, build the APK and host the website

Everything here works from a phone browser. Turn on "Desktop site" if a button is missing.

## GitHub (builds the APK and firmware)
1. Use a **public** repository (Vercel downloads the release files from it).
2. Settings > Actions > General > Workflow permissions: **Read and write permissions**.
3. Create or replace `.github/workflows/pocketlab.yml` with the supplied workflow and commit.
4. Add file > Upload files > the project ZIP > Commit.
5. Actions tab: wait for `unzip`, `validate`, `apk`, `firmware` and `release`.
6. The APK is in the run's artifacts and on the Releases page.

## Vercel (website)
1. Add New Project > import the repository. Framework preset: **Other**. Root directory: the repository root.
2. Leave build settings alone; `vercel.json` provides them.
3. The release job commits `web/release.json`, which makes Vercel redeploy with the APK and firmware.
   If the Downloads page stays empty, press **Redeploy** in Vercel.

## Signed release APK (optional)
Without secrets the workflow builds a **debug** APK. Each run may use a different debug key, so uninstall the old
app before installing a new debug build.

For a release build, create a key once and keep it safe (needs a computer or Termux with a JDK):

    keytool -genkeypair -keystore release.keystore -alias pocketlab -keyalg RSA -keysize 2048 -validity 10000
    base64 -w0 release.keystore

Add repository secrets `KEYSTORE_BASE64`, `KEYSTORE_PASSWORD`, `KEY_ALIAS`, `KEY_PASSWORD`
(Settings > Secrets and variables > Actions). Never commit the keystore or its passwords.

## Build the APK locally
    cd android
    bash ./gradlew assembleDebug    # needs JDK 17 and ANDROID_HOME pointing at the Android SDK

## If a job fails
| Job | Check |
|---|---|
| unzip, `403` on push | step 2 above |
| validate | the log names the failed check |
| apk | download the `gradle-log` artifact |
| firmware | download the `firmware-log` artifact; the APK is still released |
