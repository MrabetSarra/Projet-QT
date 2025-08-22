<?php

namespace App\Controller;

use App\Entity\Materiel;
use App\Entity\TypeMateriel;
use App\Form\MaterielType;
use App\Service\FileUploader;
use Doctrine\ORM\EntityManagerInterface;
use Symfony\Bundle\FrameworkBundle\Controller\AbstractController;
use Symfony\Component\HttpFoundation\Request;
use Symfony\Component\Routing\Annotation\Route;
use Symfony\Component\String\Slugger\SluggerInterface;
use Symfony\Component\HttpFoundation\File\Exception\FileException;
use Symfony\Component\HttpFoundation\JsonResponse;
use Endroid\QrCode\Builder\Builder;
use Endroid\QrCode\Writer\PngWriter;
use Endroid\QrCode\Encoding\Encoding;
use Endroid\QrCode\ErrorCorrectionLevel\ErrorCorrectionLevelHigh;
use Symfony\Component\HttpFoundation\Response;


#[Route('/materiel')]
class MaterielController extends AbstractController
{
    #[Route('/', name: 'app_materiel_index', methods: ['GET'])]
public function index(Request $request, EntityManagerInterface $entityManager): Response
{
    $searchTerm = $request->query->get('q', '');
    $sort = $request->query->get('sort', ''); // 'price', 'name', or 'etat'
    $order = $request->query->get('order', 'ASC'); // Only 'ASC' or 'DESC'
    $etat = $request->query->get('etat', ''); // 'DISPONIBLE', 'INDISPONIBLE', or empty

    $queryBuilder = $entityManager->getRepository(Materiel::class)->createQueryBuilder('m');

    // Filter by search term
    if (!empty($searchTerm)) {
        $queryBuilder->where('m.nom LIKE :searchTerm')
            ->setParameter('searchTerm', '%' . $searchTerm . '%');
    }

    // Filter by etat
    if (!empty($etat) && in_array($etat, ['DISPONIBLE', 'INDISPONIBLE'])) {
        $queryBuilder->andWhere('m.etat = :etat')
            ->setParameter('etat', $etat);
    }

    // Handle sorting
    if ($sort === 'price') {
        $queryBuilder->orderBy('m.prix', $order);
    } elseif ($sort === 'name') {
        $queryBuilder->orderBy('m.nom', $order);
    } elseif ($sort === 'etat') {
        $queryBuilder->orderBy('m.etat', $order);
    }

    $materiels = $queryBuilder->getQuery()->getResult();
    $typeMaterielNames = [];

    // Fetch TypeMateriel names for each Materiel
    foreach ($materiels as $materiel) {
        $typeMaterielId = $materiel->getTypeMaterielId();
        $typeMateriel = $typeMaterielId ? $entityManager->getRepository(TypeMateriel::class)->find($typeMaterielId) : null;
        $typeMaterielNames[$materiel->getId()] = $typeMateriel ? $typeMateriel->getNomm() : 'N/A';
    }

    return $this->render('materiel/index.html.twig', [
        'materiels' => $materiels,
        'typeMaterielNames' => $typeMaterielNames, // Pass TypeMateriel names to the template
        'currentSort' => $sort,
        'currentOrder' => $order,
        'searchTerm' => $searchTerm,
        'currentEtat' => $etat,
    ]);
}
    #[Route('/new', name: 'app_materiel_new', methods: ['GET', 'POST'])]
    public function new(Request $request, EntityManagerInterface $entityManager, FileUploader $fileUploader, SluggerInterface $slugger): Response
    {
        $materiel = new Materiel();
        $form = $this->createForm(MaterielType::class, $materiel);

        $form->handleRequest($request);

        if ($form->isSubmitted() && $form->isValid()) {
            $typeMateriel = $form->get('typeMaterielId')->getData();
            if ($typeMateriel) {
                $materiel->setTypeMaterielId($typeMateriel->getId());
            }

            $imageFile = $form->get('imageFile')->getData();
            if ($imageFile) {
                try {
                    $newFilename = $fileUploader->upload($imageFile, $slugger);
                    $materiel->setImagePath($newFilename);
                } catch (FileException $e) {
                    $this->addFlash('error', 'An error occurred while uploading the image.');
                }
            }

            $entityManager->persist($materiel);
            $entityManager->flush();

            $this->addFlash('success', 'Material created successfully!');
            return $this->redirectToRoute('app_materiel_index');
        }

        return $this->render('materiel/new.html.twig', [
            'form' => $form->createView(),
        ]);
    }

    #[Route('/{id}', name: 'app_materiel_show', methods: ['GET'])]
    public function show(Materiel $materiel, EntityManagerInterface $entityManager): Response
    {
        $typeMaterielId = $materiel->getTypeMaterielId();
        $typeMateriel = $typeMaterielId ? $entityManager->getRepository(TypeMateriel::class)->find($typeMaterielId) : null;
        $typeMaterielName = $typeMateriel ? $typeMateriel->getNomm() : 'N/A';

        return $this->render('materiel/show.html.twig', [
            'materiel' => $materiel,
            'typeMaterielName' => $typeMaterielName,
        ]);
    }

    #[Route('/{id}/edit', name: 'app_materiel_edit', methods: ['GET', 'POST'])]
    public function edit(Request $request, Materiel $materiel, EntityManagerInterface $entityManager, FileUploader $fileUploader, SluggerInterface $slugger): Response
    {
        $form = $this->createForm(MaterielType::class, $materiel);
        $form->handleRequest($request);

        if ($form->isSubmitted() && $form->isValid()) {
            $typeMateriel = $form->get('typeMaterielId')->getData();
            if ($typeMateriel) {
                $materiel->setTypeMaterielId($typeMateriel->getId());
            }

            $imageFile = $form->get('imageFile')->getData();
            if ($imageFile) {
                try {
                    if ($materiel->getImagePath()) {
                        $fileUploader->remove($materiel->getImagePath());
                    }

                    $newFilename = $fileUploader->upload($imageFile, $slugger);
                    $materiel->setImagePath($newFilename);
                } catch (FileException $e) {
                    $this->addFlash('error', 'An error occurred while uploading the image.');
                }
            }

            $entityManager->flush();
            $this->addFlash('success', 'Material updated successfully!');
            return $this->redirectToRoute('app_materiel_index');
        }

        return $this->render('materiel/edit.html.twig', [
            'form' => $form->createView(),
            'materiel' => $materiel,
        ]);
        
    }
    #[Route('/materiel/{id}', name: 'app_materiel_delete', methods: ['POST'])]
public function delete(Request $request, Materiel $materiel, EntityManagerInterface $entityManager): Response
{
    if ($this->isCsrfTokenValid('delete'.$materiel->getId(), $request->request->get('_token'))) {
        $entityManager->remove($materiel);
        $entityManager->flush();
    }

    return $this->redirectToRoute('app_materiel_index');
}


   

#[Route('/{id}/qr-code', name: 'admin_gestionmateriel_qr_code', methods: ['GET'])]
public function qrCode(Materiel $materiel, EntityManagerInterface $entityManager): JsonResponse
{
    try {
        $typeMaterielId = $materiel->getTypeMaterielId();
        $typeMateriel = $typeMaterielId ? $entityManager->getRepository(TypeMateriel::class)->find($typeMaterielId) : null;
        $typeMaterielName = $typeMateriel ? $typeMateriel->getNomm() : 'N/A';

        // Create the formatted display text
        $formattedText = "
══════════════════
  MATERIAL DETAILS  
══════════════════
ID          : {$materiel->getId()}
Name        : {$materiel->getNom()}
Price       : {$materiel->getPrix()} TND
Status      : {$materiel->getEtat()}
Type        : {$typeMaterielName}
══════════════════
Scanned Date: " . (new \DateTime())->format('Y-m-d H:i') . "
System      : YourCompanySystem v1.0
";

        // Generate QR code with the formatted text
        $qrCode = new QrCode($formattedText);
        $qrCode->setEncoding(new Encoding('UTF-8'));
        $qrCode->setErrorCorrectionLevel(new ErrorCorrectionLevelHigh());
        $qrCode->setSize(300);
        $qrCode->setMargin(10);

        $writer = new PngWriter();
        $result = $writer->write($qrCode);

        return new JsonResponse([
            'qr_code' => 'data:'.$result->getMimeType().';base64,'.base64_encode($result->getString()),
            'text_content' => $formattedText // Optional: if you want to display it in your UI
        ]);

    } catch (\Exception $e) {
        return new JsonResponse([
            'error' => 'Failed to generate QR code',
            'message' => $e->getMessage()
        ], Response::HTTP_INTERNAL_SERVER_ERROR);
    }
}
}