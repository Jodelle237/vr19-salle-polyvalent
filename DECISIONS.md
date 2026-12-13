# Décisions d'architecture  VR-19 (Salle polyvalente)

## Semaine 2 ( du 7 au 13 décembre 2026)  Choix du mode de déplacement

### 1. Le problème
La salle polyvalente présente de grandes distances entre la zone de régie, le fond de salle (places du public) et le plateau scénique. L'utilisateur doit pouvoir :
- se déplacer rapidement d'un point à un autre (notamment vers les 3 points de vue du public) sans ressentir de cinétose (mal des transports en VR) ;
- ajuster finement sa position autour des marques au sol et des éléments de décor lors de la mise en scène.

### 2. Les deux options envisagées

* **Option A : Déplacement continu (Smooth Locomotion) au stick/clavier**
  * *Principe :* L'utilisateur glisse de manière fluide dans la direction du regard ou du contrôleur à vitesse constante.
  * *Avantages :* Intuitif pour les habitués des jeux vidéo, permet des micro-ajustements continus autour d'un accessoire.
  * *Inconvénients :* Forte probabilité de cinétose (conflit visuel-vestibulaire), particulièrement pénalisante pour notre personne servie qui n'a jamais utilisé de casque VR.

* **Option B : Téléportation par arc parabolique (Point-and-Teleport) avec prévisualisation au sol**
  * *Principe :* L'utilisateur vise un point valide sur le sol de la salle via un rayon courbé, visualise sa future position et s'y téléporte instantanément au relâchement.
  * *Avantages :* Supprime presque totalement la cinétose (aucun mouvement d'accélération artificielle), franchit la longueur de la salle en un seul geste, et s'intègre naturellement à la logique des marques au sol de VR-19.
  * *Inconvénients :* Demande un léger temps d'adaptation de 30 secondes pour viser avec l'arc et impose d'empêcher la téléportation à travers les murs.

### 3. Le choix retenu
je retiens l'Option B (Téléportation par arc parabolique) comme mode de déplacement principal, complétée par des **raccourcis de téléportation directe vers les 3 places du public** propres au sujet VR-19.
@jodelle si tu es d'accord on continue...
### 4. La raison
Le critère prioritaire du projet est le confort d'utilisation pour une personne réelle qui découvrira l'application sans expérience préalable de la réalité virtuelle. La téléportation élimine le risque de nausée
tout en offrant une rapidité optimale pour passer du plateau aux gradins afin de vérifier la visibilité des repères au sol.

## Décision 3 : mode de déplacement dans la salle (écrite le 13 déc. 2026, semaine 2)
- **Problème** : la personne servie n'a jamais mis de casque. Il faut qu'elle puisse visiter la salle sans avoir mal au cœur (cinétose), sans se perdre, et sans manette difficile à maîtriser.
- **Option A, déplacement continu** : on avance avec un joystick, comme dans un jeu. Avantage : mouvement naturel et fluide. Inconvénient : risque de nausée pour un débutant, surtout avec un temps d'image instable.
- **Option B, téléportation** : on vise un point au sol et on s'y place d'un coup. Avantage : très peu de nausée, simple à apprendre, facile à faire fonctionner dans le simulateur. Inconvénient : moins immersif.
- **Choix** : B (téléportation).
- **Raison** : le confort compte autant que la vitesse. La personne servie est novice en VR, donc éviter l'inconfort est prioritaire. La salle fait 877 cm de long : quelques points de téléportation suffisent à la parcourir. De plus, notre temps d'image n'est pas encore mesuré, ce qui rend le déplacement continu risqué.
- **À revoir** : si le temps d'image mesuré est bon en S4, on pourra comparer avec le déplacement continu (extension possible).