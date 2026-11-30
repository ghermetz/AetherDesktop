# Aether Desktop — instructions agent

Les règles permanentes du projet sont dans [`.agents/rules/AGENTS.md`](.agents/rules/AGENTS.md) :
les lire avant toute modification. Les compétences (skills) du projet sont dans
`.agents/skills/` (index « besoin → skill » en section 4 des règles ; origine des skills
tiers dans `.agents/UPSTREAM_SKILLS.md`).

Résumé non négociable :

- Inspecter avant de modifier ; ne jamais détruire une implémentation fonctionnelle.
- Construire uniquement dans `build-audit-<nom>/` ; ne jamais exécuter `cmake --install`
  ni lancer un binaire Aether contre la session live de l'utilisateur.
- Aucune commande privilégiée, aucun paquet installé, aucune modification de `/usr`,
  `/etc`, de la session de connexion ou de SELinux sans autorisation explicite.
- Mesurer avant d'optimiser ; tester après chaque modification ; rapports en français.
