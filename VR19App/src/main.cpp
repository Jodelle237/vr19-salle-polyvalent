// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// MonProjetVR : NKXR et NKRenderer dans le même programme, avec le kit R3D (version 1.1.0),
// qui contient NKXR. Aucun casque n'est nécessaire : NKXR démarre en mode SIMULATEUR (une tête
// virtuelle qui regarde autour d'elle), et la fenêtre montre ce que voit chaque œil.
//
// Chaque image :
//   1. NKXR : WaitFrame, BeginFrame, LocateViews (la pose et le champ de vision de chaque œil) ;
//   2. NKRenderer : pour chaque œil, un sol en grille et un cube en fil de fer, projetés avec la
//      pose de l'œil, dessinés en 2D dans la moitié de la fenêtre ;
//   3. NKXR : EndFrame.
// Les deux images diffèrent un peu : l'écart entre les yeux (IPD) se voit.
//
// Arguments (facultatifs) : --images N   s'arrête seul après N images.
// Variables : NK_XR_BACKEND=openxr pour un vrai casque (OpenXR) ; NK_XR_SIM_POSE="lacet,tangage,x,y,z"
// fige la tête du simulateur ; NK_GFX_BACKEND et NK_GPU choisissent l'API et la carte.
// =============================================================================

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKAudio/NkAudio.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKContainers/String/NkStringUtils.h"
#include "NKContainers/String/NkStringBuilder.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Mesh/NkOBJLoader.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#include "NKXR/NKXR.h"

#include <chrono>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "VR19"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	struct ObjetScene {
		NkString nom;
		NkString cheminMesh;
		NkVec3f position;
		float32 rotationY = 0.f;
		bool marqueSol = false;
		NkMeshHandle mesh;
		std::vector<NkVec3f> verticesMonde;
	};

	static std::vector<ObjetScene> LireScene(const char *chemin) {
		std::vector<ObjetScene> objets;
		NkString texte;
		NkPath exe = NkPath::GetExecutableDirectory();
		NkPath exeScene = NkPath::Combine(exe.ToString().CStr(), chemin);
		texte = NkFile::ReadAllText(exeScene.ToString().CStr());
		if (texte.Empty()) {
			NkPath cwd = NkPath::GetCurrentDirectory();
			NkPath cwdScene = NkPath::Combine(cwd.ToString().CStr(), chemin);
			texte = NkFile::ReadAllText(cwdScene.ToString().CStr());
		}
		if (texte.Empty()) {
			logger.Errorf("[VR19] scene introuvable : %s\n", chemin);
			return objets;
		}

		std::vector<NkStringView> lignes;
		nkentseu::string::NkSplit(NkStringView(texte.CStr(), texte.Length()), '\n', lignes);
		for (auto ligne : lignes) {
			auto lignePropre = ligne.Trimmed();
			if (lignePropre.Empty() || lignePropre[0] == '#')
				continue;

			std::vector<NkStringView> mots;
			nkentseu::string::NkSplit(lignePropre, ' ', mots);
			std::vector<NkStringView> champs;
			for (auto mot : mots) {
				auto champ = mot.Trimmed();
				if (!champ.Empty())
					champs.push_back(champ);
			}

			if (champs.size() != 7)
				continue;

			ObjetScene objet;
			objet.nom = champs[0].ToString();
			objet.cheminMesh = champs[1].ToString();
			champs[2].ToFloat(objet.position.x);
			champs[3].ToFloat(objet.position.y);
			champs[4].ToFloat(objet.position.z);
			champs[5].ToFloat(objet.rotationY);
			int32 marque = 0;
			champs[6].ToInt32(marque);
			objet.marqueSol = (marque == 1);
			objets.push_back(objet);
		}
		return objets;
	}

	static NkString ResoudreAsset(const char *chemin) {
		NkPath exe = NkPath::GetExecutableDirectory();
		NkPath exeAsset = NkPath::Combine(exe.ToString().CStr(), chemin);
		if (NkFile::Exists(exeAsset))
			return exeAsset.ToString();

		NkPath cwd = NkPath::GetCurrentDirectory();
		NkPath cwdAsset = NkPath::Combine(cwd.ToString().CStr(), chemin);
		if (NkFile::Exists(cwdAsset))
			return cwdAsset.ToString();

		return NkString(chemin);
	}

	static bool SauvegarderScene(const std::vector<ObjetScene> &objets) {
		NkStringBuilder texte;
		texte.Append("# Format : NOM | CHEMIN_MESH | X Y Z | ROT_Y | MARQUE_SOL\n");
		for (const auto &objet : objets) {
			texte.AppendFormat("%s %s %.2f %.2f %.2f %.2f %d\n",
							   objet.nom.CStr(), objet.cheminMesh.CStr(),
							   objet.position.x, objet.position.y, objet.position.z,
							   objet.rotationY, objet.marqueSol ? 1 : 0);
		}
		NkPath exe = NkPath::GetExecutableDirectory();
		NkPath save = NkPath::Combine(exe.ToString().CStr(), "assets/scenes/scene_save.txt");
		const bool ok = NkFile::WriteAllText(save, texte.ToString());
		if (!ok)
			logger.Errorf("[VR19] sauvegarde impossible : %s\n", save.ToString().CStr());
		return ok;
	}

	static bool ImporterObjets(std::vector<ObjetScene> &objets, NkMeshSystem *meshes,
							   std::vector<NkGLTFMeshData> &geometries) {
		if (meshes == nullptr)
			return false;
		bool ok = true;
		geometries.resize(objets.size());
		for (auto &objet : objets) {
			NkString chemin = ResoudreAsset(objet.cheminMesh.CStr());
			objet.mesh = meshes->Import(chemin, false);
			if (!objet.mesh.IsValid()) {
				logger.Errorf("[VR19] OBJ invalide : %s\n", objet.cheminMesh.CStr());
				ok = false;
			}
			const usize i = &objet - &objets[0];
			if (!LoadOBJ(chemin, geometries[i])) {
				logger.Errorf("[VR19] geometrie OBJ invalide : %s\n", objet.cheminMesh.CStr());
				ok = false;
			}
			else {
				objet.verticesMonde.resize(geometries[i].vertices.Size());
				const float32 angle = objet.rotationY * 3.14159265f / 180.f;
				const float32 c = math::NkCos(angle), s = math::NkSin(angle);
				for (usize v = 0; v < geometries[i].vertices.Size(); ++v) {
					const NkVec3f &src = geometries[i].vertices[v].pos;
					const float32 rx = src.x * c - src.z * s;
					const float32 rz = src.x * s + src.z * c;
					objet.verticesMonde[v] = {
						objet.position.x + rx,
						objet.position.y + src.y,
						objet.position.z + rz
					};
				}
			}
		}
		return ok;
	}

	// La moitié de fenêtre d'un œil, en pixels.
	struct Panneau {
		float32 x, y, l, h;
	};

	// Le plan proche : un point plus près de l'œil que 5 cm n'est pas projeté.
	constexpr float32 kProche = 0.05f;

	// Un point du monde dans le repère de l'œil. Convention OpenXR : l'œil regarde vers -Z, Y vers le haut.
	NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
		return vue.orientation.Conjugate() * (monde - vue.position);
	}

	// Projette un point du repère de l'œil (devant lui : z <= -kProche) dans le panneau de cet œil.
	NkVec2f Projeter(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
		const float32 tx = local.x / -local.z;
		const float32 ty = local.y / -local.z;
		const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
		const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
		const float32 u = (tx - gauche) / (droite - gauche);
		const float32 v = (haut - ty) / (haut - bas);
		return { p.x + u * p.l, p.y + v * p.h };
	}

	// Garde la partie d'un segment d'écran qui tombe dans le panneau (Liang-Barsky) : une ligne ne
	// déborde pas chez l'autre œil. Faux si rien n'est dans le panneau. (PushClip de Render2D ne
	// découpe que dans un Begin() explicite ; ici le tracé passe par la projection par défaut.)
	bool CouperAuPanneau(const Panneau &p, NkVec2f &a, NkVec2f &b) {
		const float32 dx = b.x - a.x, dy = b.y - a.y;
		const float32 pk[4] = { -dx, dx, -dy, dy };
		const float32 qk[4] = { a.x - p.x, p.x + p.l - a.x, a.y - p.y, p.y + p.h - a.y };
		float32 t0 = 0.f, t1 = 1.f;
		for (int32 i = 0; i < 4; ++i) {
			if (pk[i] == 0.f) {
				if (qk[i] < 0.f) return false;
				continue;
			}
			const float32 t = qk[i] / pk[i];
			if (pk[i] < 0.f) { if (t > t1) return false; if (t > t0) t0 = t; }
			else { if (t < t0) return false; if (t < t1) t1 = t; }
		}
		const NkVec2f debut = { a.x + dx * t0, a.y + dy * t0 };
		b = { a.x + dx * t1, a.y + dy * t1 };
		a = debut;
		return true;
	}

	// Un segment du monde : la partie derrière le plan proche est coupée (sinon une ligne qui passe
	// sous les pieds disparaîtrait tout entière), puis le segment est tracé dans le panneau.
	void Segment(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &a, const NkVec3f &b,
				 const NkVec4f &couleur) {
		NkVec3f la = VersOeil(vue, a), lb = VersOeil(vue, b);
		const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
		if (!aDevant && !bDevant) return;
		if (!aDevant || !bDevant) {
			const float32 t = (-kProche - la.z) / (lb.z - la.z);
			const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
			if (!aDevant) la = coupe; else lb = coupe;
		}
		NkVec2f ea = Projeter(vue, p, la), eb = Projeter(vue, p, lb);
		if (CouperAuPanneau(p, ea, eb)) r2d->DrawLine(ea, eb, couleur, 2.f);
	}

	void DessinerArc(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p,
					 const NkVec3f &depart, const NkVec3f &arrivee) {
		const NkVec4f couleur = { 0.15f, 0.90f, 0.35f, 1.f };
		NkVec3f precedent = depart;
		for (int32 i = 1; i <= 24; ++i) {
			const float32 t = (float32)i / 24.f;
			const float32 arc = 1.2f * t * (1.f - t);
			NkVec3f courant = {
				depart.x + (arrivee.x - depart.x) * t,
				depart.y + (arrivee.y - depart.y) * t + arc,
				depart.z + (arrivee.z - depart.z) * t
			};
			Segment(r2d, vue, p, precedent, courant, couleur);
			precedent = courant;
		}
	}

	void DessinerPanneau(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p,
						 NkTextRenderer *texte, NkFontHandle police) {
		const NkVec4f couleur = { 0.10f, 0.55f, 0.85f, 1.f };
		const NkVec3f a = { -1.2f, 1.4f, -2.f };
		const NkVec3f b = { 1.2f, 1.4f, -2.f };
		const NkVec3f c = { 1.2f, 0.6f, -2.f };
		const NkVec3f d = { -1.2f, 0.6f, -2.f };
		Segment(r2d, vue, p, a, b, couleur);
		Segment(r2d, vue, p, b, c, couleur);
		Segment(r2d, vue, p, c, d, couleur);
		Segment(r2d, vue, p, d, a, couleur);
		const NkVec2f top = Projeter(vue, p, VersOeil(vue, a));
		if (texte != nullptr) {
			texte->DrawText({ top.x + 10.f, top.y + 10.f },
							"VR19 - Salle polyvalente", police, 18.f, 0xFFFFFFFF);
			texte->DrawText({ top.x + 10.f, top.y + 35.f },
							"T: cible, Entree: confirmer", police, 15.f, 0xFFFFFFFF);
			texte->DrawText({ top.x + 10.f, top.y + 55.f },
							"1-5: objet, G: saisir, fleches: deplacer", police, 15.f, 0xFFFFFFFF);
		}
	}

	void DessinerObjet(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p,
					   const ObjetScene &objet, const NkGLTFMeshData &geo,
					   bool selectionne, bool saisi) {
		const NkVec4f couleur = saisi ? NkVec4f{ 1.f, 0.15f, 0.10f, 1.f }
									  : (selectionne ? NkVec4f{ 1.f, 0.65f, 0.15f, 1.f }
													 : NkVec4f{ 0.15f, 0.75f, 0.95f, 1.f });
		for (usize i = 0; i + 2 < geo.indices.Size(); i += 3) {
			const uint32 a = geo.indices[i], b = geo.indices[i + 1], d = geo.indices[i + 2];
			Segment(r2d, vue, p, objet.verticesMonde[a], objet.verticesMonde[b], couleur);
			Segment(r2d, vue, p, objet.verticesMonde[b], objet.verticesMonde[d], couleur);
			Segment(r2d, vue, p, objet.verticesMonde[d], objet.verticesMonde[a], couleur);
		}
	}

	// Ce que voit un œil : une grille au sol et un cube d'un mètre, à trois mètres devant.
	void DessinerOeil(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p,
					  const std::vector<ObjetScene> &objets,
					  const std::vector<NkGLTFMeshData> &geometries,
					  int32 selectionne, bool saisi, bool arcVisible,
					  const NkVec3f &cibleTeleport,
					  NkTextRenderer *texte, NkFontHandle police) {
		r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.06f, 0.07f, 0.10f, 1.f });
		const NkVec4f grille = { 0.30f, 0.32f, 0.38f, 1.f };
		const NkVec4f mur = { 0.55f, 0.57f, 0.62f, 1.f };
		const NkVec4f orange = { 0.95f, 0.60f, 0.20f, 1.f };
		const float32 xMin = -3.505f, xMax = 3.505f, zMin = -8.77f, zMax = 0.f, yMax = 3.50f;

		// Sol de la salle 001 : 8,77 m de long, 7,01 m de large.
		for (int32 i = -3; i <= 3; ++i)
			Segment(r2d, vue, p, { (float32)i, 0.f, zMin }, { (float32)i, 0.f, zMax }, grille);
		Segment(r2d, vue, p, { xMin, 0.f, zMin }, { xMin, 0.f, zMax }, grille);
		Segment(r2d, vue, p, { xMax, 0.f, zMin }, { xMax, 0.f, zMax }, grille);
		for (int32 i = -8; i <= 0; ++i)
			Segment(r2d, vue, p, { xMin, 0.f, (float32)i }, { xMax, 0.f, (float32)i }, grille);
		Segment(r2d, vue, p, { xMin, 0.f, zMin }, { xMax, 0.f, zMin }, grille);

		// Mur du fond, deux murs latéraux et plafond à 3,50 m.
		for (int32 i = -3; i <= 3; ++i)
			Segment(r2d, vue, p, { (float32)i, 0.f, zMin }, { (float32)i, yMax, zMin }, mur);
		Segment(r2d, vue, p, { xMin, 0.f, zMin }, { xMin, yMax, zMin }, mur);
		Segment(r2d, vue, p, { xMax, 0.f, zMin }, { xMax, yMax, zMin }, mur);
		for (int32 i = 0; i <= 3; ++i)
			Segment(r2d, vue, p, { xMin, (float32)i, zMin }, { xMax, (float32)i, zMin }, mur);
		Segment(r2d, vue, p, { xMin, yMax, zMin }, { xMax, yMax, zMin }, mur);
		for (int32 i = -8; i <= 0; ++i) {
			Segment(r2d, vue, p, { xMin, 0.f, (float32)i }, { xMin, yMax, (float32)i }, mur);
			Segment(r2d, vue, p, { xMax, 0.f, (float32)i }, { xMax, yMax, (float32)i }, mur);
		}
		for (int32 i = 0; i <= 3; ++i) {
			Segment(r2d, vue, p, { xMin, (float32)i, zMin }, { xMin, (float32)i, zMax }, mur);
			Segment(r2d, vue, p, { xMax, (float32)i, zMin }, { xMax, (float32)i, zMax }, mur);
		}
		for (int32 i = -3; i <= 3; ++i)
			Segment(r2d, vue, p, { (float32)i, yMax, zMin }, { (float32)i, yMax, zMax }, mur);
		for (int32 i = -8; i <= 0; ++i)
			Segment(r2d, vue, p, { xMin, yMax, (float32)i }, { xMax, yMax, (float32)i }, mur);
		DessinerPanneau(r2d, vue, p, texte, police);

		// Un mètre virtuel posé dans la scène : une barre verticale de 1 m avec dix traits de 10 cm.
		Segment(r2d, vue, p, { 0.f, 0.f, -2.5f }, { 0.f, 1.f, -2.5f }, orange);
		for (int32 i = 0; i <= 10; ++i) {
			const float32 y = (float32)i * 0.1f;
			Segment(r2d, vue, p, { -0.05f, y, -2.5f }, { 0.05f, y, -2.5f }, orange);
		}
		for (usize i = 0; i < objets.size(); ++i)
			DessinerObjet(r2d, vue, p, objets[i], geometries[i], (int32)i == selectionne,
						  saisi && (int32)i == selectionne);
		if (arcVisible)
			DessinerArc(r2d, vue, p, vue.position, cibleTeleport);
		r2d->DrawRect({ p.x, p.y, p.l, p.h }, { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);
	}

	struct Options {
		uint64 images = 0;
		bool stereo = true;
	};

	Options LireOptions(const NkEntryState &state) {
		Options o;
		for (usize i = 0; i + 1 < state.args.Size(); ++i) {
			uint64 n = 0;
			if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n))
				o.images = n;
		}
		for (usize i = 0; i < state.args.Size(); ++i) {
			if (state.args[i] == "--no-stereo")
				o.stereo = false;
		}
		return o;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	const Options options = LireOptions(state);
	const uint64 imagesMax = options.images;

	NkWindowConfig cfg;
	cfg.title = "VR19 - salle polyvalente";
	cfg.width = 960;
	cfg.height = 480;
	cfg.centered = true;
	cfg.vsync = true;
	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		logger.Errorf("[VR19] la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	// La session XR : le simulateur par défaut ; NK_XR_BACKEND=openxr pour un casque.
	nkxr::NkXrSessionDesc xd;
	xd.window = &fenetre;
	nkxr::NkXrApplyEnvOverrides(xd);
	nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
	if (session == nullptr) {
		logger.Errorf("[VR19] la session XR a ete refusee\n");
		return 2;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		logger.Errorf("[VR19] aucune API graphique disponible\n");
		nkxr::NkXrSession::Destroy(session);
		return 3;
	}
	NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
	if (rEcran == nullptr || !rEcran->Initialize()) {
		logger.Errorf("[VR19] le renderer n'a pas pu s'initialiser\n");
		nkxr::NkXrSession::Destroy(session);
		NkDeviceFactory::Destroy(device);
		return 4;
	}
	audio::AudioEngine &audioEngine = audio::AudioEngine::Instance();
	if (!audioEngine.Initialize()) {
		logger.Errorf("[VR19] moteur audio n'a pas pu s'initialiser\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		nkxr::NkXrSession::Destroy(session);
		return 7;
	}
	audioEngine.GenerateSyntheticHrtf();
	audio::VoiceParams sonParams;
	sonParams.volume = 0.20f;
	sonParams.source3d.position[0] = 0.f;
	sonParams.source3d.position[1] = 1.f;
	sonParams.source3d.position[2] = -2.f;
	sonParams.source3d.positional = true;
	sonParams.source3d.useHrtf = true;
	audioEngine.PlayProcedural([](float32 *buffer, int32 frames, int32 channels) {
		static float32 phase = 0.f;
		static int32 restant = 24000;
		for (int32 i = 0; i < frames; ++i) {
			const float32 valeur = restant > 0 ? math::NkSin(phase) * 0.18f : 0.f;
			for (int32 c = 0; c < channels; ++c)
				buffer[i * channels + c] = valeur;
			phase += 2.f * 3.14159265f * 440.f / 48000.f;
			if (restant > 0) --restant;
		}
	}, sonParams);
	NkTextRenderer *texte = rEcran->GetTextRenderer();
	NkFontHandle police = texte != nullptr ? texte->GetDefaultFont() : NkFontHandle::Null();
	std::vector<ObjetScene> objets = LireScene("assets/scenes/scene_01.txt");
	std::vector<NkGLTFMeshData> geometries;
	if (!ImporterObjets(objets, rEcran->GetMeshSystem(), geometries)) {
		logger.Errorf("[VR19] un objet n'a pas pu etre charge\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		nkxr::NkXrSession::Destroy(session);
		return 6;
	}
	logger.Infof("[VR19] objets charges : %llu\n", (unsigned long long)objets.size());
	logger.Infof("[VR19] API graphique : %s ; systeme XR : %s\n", NkGraphicsApiName(devInit.api),
				 session->GetSystemInfo().systemName);

	const float32 demi = options.stereo ? (float32)devInit.width * 0.5f : (float32)devInit.width;
	const Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = {
		{ 0.f, 0.f, demi, (float32)devInit.height },
		{ options.stereo ? demi : 0.f, 0.f, options.stereo ? demi : 0.f,
		  options.stereo ? (float32)devInit.height : 0.f }
	};
	nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
	uint64 image = 0, vuesLocalisees = 0;
	bool tourne = true;
	int32 selectionne = 0;
	bool saisi = false;
	int32 teleportation = 0;
	NkVec3f decalageTeleport;
	NkVec3f cibleTeleport;
	bool arcVisible = false;
	const NkVec3f pointsTeleport[3] = {
		{ -3.f, 0.f, -8.f }, { 0.f, 0.f, -8.f }, { 3.f, 0.f, -8.f }
	};
	const char *scenes[2] = {
		"assets/scenes/scene_01.txt",
		"assets/scenes/scene_02.txt"
	};
	int32 sceneCourante = 0;
	std::vector<std::vector<ObjetScene>> sceneStates(2);
	const auto debutMesure = std::chrono::steady_clock::now();
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
			if (auto *touche = ev->As<NkKeyPressEvent>()) {
				if (touche->GetKey() == NkKey::NK_G)
					saisi = !saisi;
				if (touche->GetKey() == NkKey::NK_T) {
					teleportation = (teleportation + 1) % 3;
					cibleTeleport = pointsTeleport[teleportation];
					arcVisible = true;
					logger.Infof("[VR19] cible teleportation %d, Entrée pour confirmer\n", teleportation + 1);
				}
				if (touche->GetKey() == NkKey::NK_ENTER && arcVisible) {
					decalageTeleport = cibleTeleport;
					arcVisible = false;
					logger.Infof("[VR19] teleportation confirme %d\n", teleportation + 1);
				}
				if (touche->GetKey() == NkKey::NK_S) {
					if (SauvegarderScene(objets))
						logger.Infof("[VR19] arrangement sauvegarde\n");
				}
				if (touche->GetKey() == NkKey::NK_L) {
					std::vector<ObjetScene> charge = LireScene("assets/scenes/scene_save.txt");
					if (!charge.empty() && ImporterObjets(charge, rEcran->GetMeshSystem(), geometries)) {
						objets = charge;
						sceneStates[sceneCourante] = objets;
						logger.Infof("[VR19] arrangement recharge\n");
					}
				}
				if (touche->GetKey() == NkKey::NK_N) {
					sceneStates[sceneCourante] = objets;
					sceneCourante = (sceneCourante + 1) % 2;
					if (!sceneStates[sceneCourante].empty()) {
						objets = sceneStates[sceneCourante];
						ImporterObjets(objets, rEcran->GetMeshSystem(), geometries);
						logger.Infof("[VR19] scene %d chargee\n", sceneCourante + 1);
					}
					else {
						std::vector<ObjetScene> charge = LireScene(scenes[sceneCourante]);
						if (!charge.empty() && ImporterObjets(charge, rEcran->GetMeshSystem(), geometries)) {
							objets = charge;
							sceneStates[sceneCourante] = objets;
							logger.Infof("[VR19] scene %d chargee\n", sceneCourante + 1);
						}
					}
				}
			}
		}
		if (NkInput.IsKeyDown(NkKey::NK_NUM1)) selectionne = 0;
		if (NkInput.IsKeyDown(NkKey::NK_NUM2)) selectionne = 1;
		if (NkInput.IsKeyDown(NkKey::NK_NUM3)) selectionne = 2;
		if (NkInput.IsKeyDown(NkKey::NK_NUM4)) selectionne = 3;
		if (NkInput.IsKeyDown(NkKey::NK_NUM5)) selectionne = 4;
		if (saisi && !objets.empty()) {
			NkVec3f &p = objets[selectionne].position;
			if (NkInput.IsKeyDown(NkKey::NK_LEFT)) p.x -= 0.02f;
			if (NkInput.IsKeyDown(NkKey::NK_RIGHT)) p.x += 0.02f;
			if (NkInput.IsKeyDown(NkKey::NK_UP)) p.z -= 0.02f;
			if (NkInput.IsKeyDown(NkKey::NK_DOWN)) p.z += 0.02f;
			if (NkInput.IsKeyDown(NkKey::NK_Q)) p.y -= 0.02f;
			if (NkInput.IsKeyDown(NkKey::NK_E)) p.y += 0.02f;
			const float32 angle = objets[selectionne].rotationY * 3.14159265f / 180.f;
			const float32 c = math::NkCos(angle), s = math::NkSin(angle);
			for (usize v = 0; v < geometries[selectionne].vertices.Size(); ++v) {
				const NkVec3f &src = geometries[selectionne].vertices[v].pos;
				const float32 rx = src.x * c - src.z * s;
				const float32 rz = src.x * s + src.z * c;
				objets[selectionne].verticesMonde[v] = {
					p.x + rx, p.y + src.y, p.z + rz
				};
			}
		}
		nkxr::NkXrEvent xe;
		while (session->PollEvent(xe)) {
			if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
				xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
				session->Begin();
		}
		if (!tourne) break;

		bool vuesOk = false;
		nkxr::NkXrFrameState fs;
		const bool xrImage = session->WaitFrame(fs);
		if (xrImage) {
			session->BeginFrame();
			const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
			vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
			if (vuesOk) {
				audioEngine.SetListenerPosition(vues[0].position.x, vues[0].position.y, vues[0].position.z);
				const NkVec3f avant = vues[0].orientation * NkVec3f{ 0.f, 0.f, -1.f };
				const NkVec3f haut = vues[0].orientation * NkVec3f{ 0.f, 1.f, 0.f };
				audioEngine.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);
				for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
					vues[oeil].position.x += decalageTeleport.x;
					vues[oeil].position.y += decalageTeleport.y;
					vues[oeil].position.z += decalageTeleport.z;
				}
			}
			if (vuesOk) ++vuesLocalisees;
		}

		if (rEcran->BeginFrame()) {
			if (auto *r2d = rEcran->GetRender2D()) {
				for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
					if (!options.stereo && oeil > 0)
						continue;
					if (vuesOk)
						DessinerOeil(r2d, vues[oeil], panneaux[oeil], objets, geometries,
									 selectionne, saisi, arcVisible,
									 vues[oeil].position + cibleTeleport,
									 texte, police);
					else
						r2d->FillRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
									  { 0.2f, 0.05f, 0.05f, 1.f });
				}
			}
			rEcran->Present(); // Present AVANT EndFrame : Present soumet l'image
			rEcran->EndFrame();
		}

		if (xrImage) {
			nkxr::NkXrFrameEndInfo fe;
			fe.displayTime = fs.predictedDisplayTime;
			session->EndFrame(fe);
		}

		++image;
		if (imagesMax != 0 && image >= imagesMax) tourne = false;
	}

	const auto finMesure = std::chrono::steady_clock::now();
	const double tempsImageMs = image != 0
		? std::chrono::duration<double, std::milli>(finMesure - debutMesure).count() / (double)image
		: 0.0;
	logger.Infof("[VR19] temps d'image moyen : %.3f ms (%llu images), vues localisees : %llu\n",
				 tempsImageMs, (unsigned long long)image, (unsigned long long)vuesLocalisees);
	nkxr::NkXrSession::Destroy(session);
	audioEngine.Shutdown();
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return vuesLocalisees > 0 ? 0 : 5;
}
