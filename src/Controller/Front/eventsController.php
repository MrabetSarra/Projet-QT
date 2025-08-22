<?php

namespace App\Controller\Front;

use Symfony\Bundle\FrameworkBundle\Controller\AbstractController;
use Symfony\Component\HttpFoundation\Response;
use Symfony\Component\Routing\Annotation\Route;

class eventsController extends AbstractController
{
    #[Route('/events', name: 'app_events')]
    public function index(): Response
    {
        // You can fetch events from database here if needed
        // $events = $this->getDoctrine()->getRepository(Event::class)->findAll();

        return $this->render('Front/events.html.twig', [
            // 'events' => $events, // Pass events to template if needed
            'page_title' => 'Upcoming Events',
        ]);
    }
}
