# Spectrum Audio 1.0.0 • Compilation Apple pour Kodi 22

Ce dossier contient le projet complet avec l’icône Spectrum. Les quatre cibles utilisent les mêmes sources C++. Aucun Mac personnel requis pour GitHub Actions.

1. Décompresse cette archive. Dans le dépôt GitHub visualization.spectrumaudio, sélectionne la branche par défaut, généralement main.
2. Envoie tout le contenu de 01-sources à la racine du dépôt, y compris .github. Vérifie la présence de .github/workflows/apple.yml.
3. Depuis le navigateur, utilise Add file → Upload files ou ouvre chaque fichier existant, clique sur le crayon, remplace le contenu et valide avec Commit changes. Vérifie que le chemin est bien .github/workflows/apple.yml. Si la branche est protégée, fusionne les modifications sur la branche par défaut.
4. Dans Actions → Build Apple ZIPs → Run workflow, choisis la branche qui contient les changements. Vérifie le quota des machines macOS avant de lancer.
5. Sélectionne appletvos-arm64 pour Apple TV, iphoneos-arm64 pour iPhone et iPad, macosx-arm64 pour Mac Apple Silicon, macosx-x86_64 pour Mac Intel ou all pour les quatre.
6. Valide Run workflow. Ouvre l’exécution terminée. Dans Artifacts, télécharge SpectrumAudio suivi du nom de la cible. Décompresse une seule fois le téléchargement GitHub pour récupérer le ZIP expérimental interne.
7. Si la compilation échoue, consulte la première étape rouge. Aucun ZIP n’est produit pour une cible en échec.

Les ZIP ne sont pas signés pour distribution. Sur iOS, iPadOS et tvOS, l’intégration à une application Kodi signée peut être nécessaire. La création du ZIP ne garantit pas son installation ou son fonctionnement. Pour la compilation sur Mac avec Xcode, voir docs/APPLE.md.
